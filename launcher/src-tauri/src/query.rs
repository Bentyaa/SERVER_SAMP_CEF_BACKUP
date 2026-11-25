use serde::Serialize;
use std::net::{IpAddr, Ipv4Addr, SocketAddr, SocketAddrV4, ToSocketAddrs, UdpSocket};
use std::time::{Duration, Instant};

const QUERY_TIMEOUT: Duration = Duration::from_millis(1200);
const MAX_PLAYERS_PACKET_BYTES: usize = 8192;
const SAMP_OPCODE_D_MAX_PLAYERS: u16 = 100;

#[derive(Debug, Serialize, PartialEq, Eq)]
pub struct ServerStatus {
    pub online: bool,
    pub passworded: bool,
    pub players: u16,
    pub max_players: u16,
    pub hostname: String,
    pub gamemode: String,
    pub language: String,
    pub ping_ms: u64,
}

#[derive(Debug, Clone, Serialize, PartialEq, Eq)]
pub struct OnlinePlayer {
    pub id: u8,
    pub name: String,
    pub score: i32,
    pub ping: u32,
}

#[derive(Debug, Clone, Serialize, PartialEq, Eq)]
pub struct OnlinePlayersResult {
    pub status: String,
    pub message: String,
    pub total_online: Option<u16>,
    pub players: Vec<OnlinePlayer>,
}

fn build_query_packet(ip: Ipv4Addr, port: u16, opcode: u8) -> [u8; 11] {
    let octets = ip.octets();
    let p_lo = (port & 0xFF) as u8;
    let p_hi = ((port >> 8) & 0xFF) as u8;
    [
        b'S', b'A', b'M', b'P',
        octets[0], octets[1], octets[2], octets[3],
        p_lo, p_hi,
        opcode,
    ]
}

fn resolve_ipv4_target(host: &str, port: u16) -> Option<SocketAddrV4> {
    (host, port).to_socket_addrs().ok()?.find_map(|sa| match sa {
        SocketAddr::V4(v4) => Some(v4),
        SocketAddr::V6(_) => None,
    })
}

fn read_u16_le(buf: &[u8], offset: &mut usize) -> Option<u16> {
    let end = offset.checked_add(2)?;
    if end > buf.len() {
        return None;
    }
    let val = u16::from_le_bytes([buf[*offset], buf[*offset + 1]]);
    *offset = end;
    Some(val)
}

fn read_u32_le(buf: &[u8], offset: &mut usize) -> Option<u32> {
    let end = offset.checked_add(4)?;
    if end > buf.len() {
        return None;
    }
    let val = u32::from_le_bytes([
        buf[*offset],
        buf[*offset + 1],
        buf[*offset + 2],
        buf[*offset + 3],
    ]);
    *offset = end;
    Some(val)
}

fn read_i32_le(buf: &[u8], offset: &mut usize) -> Option<i32> {
    read_u32_le(buf, offset).map(|v| v as i32)
}

fn read_u32_len_string(buf: &[u8], offset: &mut usize) -> Option<String> {
    let len = read_u32_le(buf, offset)? as usize;
    let end = offset.checked_add(len)?;
    if end > buf.len() {
        return None;
    }
    let s = String::from_utf8_lossy(&buf[*offset..end]).to_string();
    *offset = end;
    Some(s)
}

fn is_bidi_control(c: char) -> bool {
    matches!(
        c,
        '\u{200E}' | '\u{200F}' | '\u{202A}'..='\u{202E}' | '\u{2066}'..='\u{2069}'
    )
}

pub fn sanitize_player_name(raw: &[u8]) -> String {
    String::from_utf8_lossy(raw)
        .chars()
        .filter(|c| !c.is_control() && !is_bidi_control(*c))
        .collect::<String>()
        .trim()
        .to_string()
}

pub fn parse_info_response(buf: &[u8], ping_ms: u64) -> Option<ServerStatus> {
    if buf.len() < 16 || &buf[0..4] != b"SAMP" || buf[10] != b'i' {
        return None;
    }
    let mut offset = 11;
    let passworded = buf[offset] != 0;
    offset += 1;
    let players = read_u16_le(buf, &mut offset)?;
    let max_players = read_u16_le(buf, &mut offset)?;
    let hostname = read_u32_len_string(buf, &mut offset)?;
    let gamemode = read_u32_len_string(buf, &mut offset)?;
    let language = read_u32_len_string(buf, &mut offset)?;

    Some(ServerStatus {
        online: true,
        passworded,
        players,
        max_players,
        hostname,
        gamemode,
        language,
        ping_ms,
    })
}

/// Parsing aman paket SA-MP UDP opcode `'d'` (detailed players):
/// - Menolak paket melebihi batas ukuran atau header/entry terpotong tanpa panic.
/// - Memvalidasi header `SAMP` + opcode `'d'` (serta kecocokan IP/port jika diberikan).
/// - Membatasi jumlah pemain maksimal sesuai protokol SA-MP (<= 100).
/// - Membuang seluruh karakter kontrol dan bidi control dari nama pemain.
pub fn parse_detailed_players_response(
    buf: &[u8],
    expected_header: Option<&[u8; 11]>,
) -> Result<Vec<OnlinePlayer>, String> {
    if buf.len() > MAX_PLAYERS_PACKET_BYTES {
        return Err(format!(
            "Ukuran paket ({} B) melebihi batas aman ({MAX_PLAYERS_PACKET_BYTES} B).",
            buf.len()
        ));
    }
    if buf.len() < 13 {
        return Err("Header paket daftar pemain terpotong.".to_string());
    }
    if &buf[0..4] != b"SAMP" || buf[10] != b'd' {
        return Err("Signature atau opcode paket bukan SA-MP 'd'.".to_string());
    }
    if let Some(hdr) = expected_header {
        if &buf[0..11] != hdr {
            return Err("Header IP/port respons tidak cocok dengan permintaan.".to_string());
        }
    }

    let mut offset = 11usize;
    let count = read_u16_le(buf, &mut offset)
        .ok_or_else(|| "Field jumlah pemain terpotong.".to_string())?;
    if count > SAMP_OPCODE_D_MAX_PLAYERS {
        return Err(format!(
            "Jumlah pemain pada paket ({count}) melebihi batas protokol SA-MP ({SAMP_OPCODE_D_MAX_PLAYERS})."
        ));
    }

    let mut players = Vec::with_capacity(count as usize);
    for idx in 0..count {
        if offset >= buf.len() {
            return Err(format!("Data pemain ke-{idx} terpotong pada field ID."));
        }
        let id = buf[offset];
        offset += 1;

        if offset >= buf.len() {
            return Err(format!("Data pemain ke-{idx} terpotong pada panjang nama."));
        }
        let name_len = buf[offset] as usize;
        offset += 1;

        let name_end = offset
            .checked_add(name_len)
            .ok_or_else(|| "Overflow panjang nama pemain.".to_string())?;
        if name_end > buf.len() {
            return Err(format!("Data nama pemain ke-{idx} terpotong."));
        }
        let name = sanitize_player_name(&buf[offset..name_end]);
        offset = name_end;

        let score = read_i32_le(buf, &mut offset)
            .ok_or_else(|| format!("Data skor pemain ke-{idx} terpotong."))?;
        let ping = read_u32_le(buf, &mut offset)
            .ok_or_else(|| format!("Data ping pemain ke-{idx} terpotong."))?;

        players.push(OnlinePlayer {
            id,
            name,
            score,
            ping,
        });
    }

    if offset != buf.len() {
        return Err("Paket daftar pemain mengandung sisa byte rusak.".to_string());
    }

    Ok(players)
}

pub fn query_server(host: &str, port: u16) -> ServerStatus {
    let offline = ServerStatus {
        online: false,
        passworded: false,
        players: 0,
        max_players: 0,
        hostname: String::new(),
        gamemode: String::new(),
        language: String::new(),
        ping_ms: 0,
    };

    let Some(target) = resolve_ipv4_target(host, port) else {
        return offline;
    };

    let Ok(socket) = UdpSocket::bind(SocketAddr::new(IpAddr::V4(Ipv4Addr::UNSPECIFIED), 0)) else {
        return offline;
    };
    let _ = socket.set_read_timeout(Some(QUERY_TIMEOUT));
    let _ = socket.set_write_timeout(Some(QUERY_TIMEOUT));

    let packet = build_query_packet(*target.ip(), port, b'i');
    let start = Instant::now();
    if socket.send_to(&packet, target).is_err() {
        return offline;
    }

    let mut recv_buf = [0u8; 2048];
    match socket.recv_from(&mut recv_buf) {
        Ok((n, _)) => {
            let ping = start.elapsed().as_millis() as u64;
            parse_info_response(&recv_buf[..n], ping).unwrap_or(offline)
        }
        Err(_) => offline,
    }
}

pub fn query_online_players(host: &str, port: u16) -> OnlinePlayersResult {
    let offline_result = OnlinePlayersResult {
        status: "offline".to_string(),
        message: "Server sedang offline atau tidak merespons query UDP.".to_string(),
        total_online: None,
        players: Vec::new(),
    };

    let Some(target) = resolve_ipv4_target(host, port) else {
        return offline_result;
    };

    let Ok(socket) = UdpSocket::bind(SocketAddr::new(IpAddr::V4(Ipv4Addr::UNSPECIFIED), 0)) else {
        return OnlinePlayersResult {
            status: "error".to_string(),
            message: "Gagal membuka soket UDP lokal untuk query pemain.".to_string(),
            total_online: None,
            players: Vec::new(),
        };
    };
    let _ = socket.set_read_timeout(Some(QUERY_TIMEOUT));
    let _ = socket.set_write_timeout(Some(QUERY_TIMEOUT));

    let packet = build_query_packet(*target.ip(), port, b'd');
    if socket.send_to(&packet, target).is_err() {
        return offline_result;
    }

    let mut recv_buf = vec![0u8; MAX_PLAYERS_PACKET_BYTES + 1];
    match socket.recv_from(&mut recv_buf) {
        Ok((n, from)) => {
            if from != SocketAddr::V4(target) {
                return OnlinePlayersResult {
                    status: "error".to_string(),
                    message: "Respons UDP diterima dari alamat yang tidak sesuai.".to_string(),
                    total_online: None,
                    players: Vec::new(),
                };
            }
            if n > MAX_PLAYERS_PACKET_BYTES {
                return OnlinePlayersResult {
                    status: "error".to_string(),
                    message: "Paket daftar pemain dari server melebihi batas ukuran aman.".to_string(),
                    total_online: None,
                    players: Vec::new(),
                };
            }
            match parse_detailed_players_response(&recv_buf[..n], Some(&packet)) {
                Ok(players) => {
                    let count = players.len() as u16;
                    let msg = if count == 0 {
                        "Belum ada pemain yang sedang online.".to_string()
                    } else {
                        String::new()
                    };
                    OnlinePlayersResult {
                        status: "ok".to_string(),
                        message: msg,
                        total_online: Some(count),
                        players,
                    }
                }
                Err(err) => OnlinePlayersResult {
                    status: "error".to_string(),
                    message: format!("Paket daftar pemain tidak valid: {err}"),
                    total_online: None,
                    players: Vec::new(),
                },
            }
        }
        Err(_) => {
            // Opcode 'd' tidak dibalas: cek opcode 'i' agar bisa membedakan server offline vs pembatasan (>100 / query detail nonaktif)
            let info = query_server(host, port);
            if !info.online {
                return offline_result;
            }
            if info.players == 0 {
                return OnlinePlayersResult {
                    status: "ok".to_string(),
                    message: "Belum ada pemain yang sedang online.".to_string(),
                    total_online: Some(0),
                    players: Vec::new(),
                };
            }
            if info.players > SAMP_OPCODE_D_MAX_PLAYERS {
                return OnlinePlayersResult {
                    status: "limited".to_string(),
                    message: format!(
                        "Server memiliki {} pemain online (>100); protokol SA-MP opcode 'd' membatasi daftar detail maksimal 100 pemain.",
                        info.players
                    ),
                    total_online: Some(info.players),
                    players: Vec::new(),
                };
            }
            OnlinePlayersResult {
                status: "limited".to_string(),
                message: format!(
                    "Server online ({} pemain), tetapi daftar detail pemain (opcode 'd') dibatasi atau tidak diaktifkan oleh server.",
                    info.players
                ),
                total_online: Some(info.players),
                players: Vec::new(),
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn build_valid_players_packet(ip: Ipv4Addr, port: u16, entries: &[(u8, &[u8], i32, u32)]) -> Vec<u8> {
        let mut pkt = build_query_packet(ip, port, b'd').to_vec();
        pkt.extend_from_slice(&(entries.len() as u16).to_le_bytes());
        for (id, name, score, ping) in entries {
            pkt.push(*id);
            pkt.push(name.len() as u8);
            pkt.extend_from_slice(name);
            pkt.extend_from_slice(&score.to_le_bytes());
            pkt.extend_from_slice(&ping.to_le_bytes());
        }
        pkt
    }

    #[test]
    fn parses_samp_info_packet() {
        let mut pkt = build_query_packet(Ipv4Addr::new(127, 0, 0, 1), 7777, b'i').to_vec();
        pkt.push(0); // passworded = false
        pkt.extend_from_slice(&12u16.to_le_bytes()); // players
        pkt.extend_from_slice(&50u16.to_le_bytes()); // max_players
        for s in ["Nusantara Roleplay Dev", "Roleplay ID v0.1", "Indonesia"] {
            pkt.extend_from_slice(&(s.len() as u32).to_le_bytes());
            pkt.extend_from_slice(s.as_bytes());
        }
        let parsed = parse_info_response(&pkt, 15).expect("must parse");
        assert!(parsed.online);
        assert_eq!(parsed.players, 12);
        assert_eq!(parsed.max_players, 50);
        assert_eq!(parsed.hostname, "Nusantara Roleplay Dev");
        assert_eq!(parsed.gamemode, "Roleplay ID v0.1");
        assert_eq!(parsed.language, "Indonesia");
        assert_eq!(parsed.ping_ms, 15);
    }

    #[test]
    fn parses_valid_detailed_players_packet_and_strips_control_chars() {
        let ip = Ipv4Addr::new(127, 0, 0, 1);
        let hdr = build_query_packet(ip, 7777, b'd');

        // 0 pemain valid
        let empty_pkt = build_valid_players_packet(ip, 7777, &[]);
        let empty_parsed = parse_detailed_players_response(&empty_pkt, Some(&hdr)).expect("0 players ok");
        assert!(empty_parsed.is_empty());

        // 2 pemain dengan karakter kontrol & bidi override pada nama
        let dirty_name = format!("Budi\0\r\n\x1b_Santoso\u{202E}");
        let pkt = build_valid_players_packet(
            ip,
            7777,
            &[
                (0, dirty_name.as_bytes(), 12, 34),
                (7, b"Siti_Rahma", -3, 120),
            ],
        );
        let parsed = parse_detailed_players_response(&pkt, Some(&hdr)).expect("must parse valid players");
        assert_eq!(parsed.len(), 2);
        assert_eq!(
            parsed[0],
            OnlinePlayer {
                id: 0,
                name: "Budi_Santoso".to_string(),
                score: 12,
                ping: 34,
            }
        );
        assert_eq!(
            parsed[1],
            OnlinePlayer {
                id: 7,
                name: "Siti_Rahma".to_string(),
                score: -3,
                ping: 120,
            }
        );
    }

    #[test]
    fn rejects_truncated_detailed_players_packets_without_panic() {
        let ip = Ipv4Addr::new(127, 0, 0, 1);
        let hdr = build_query_packet(ip, 7777, b'd');
        let full = build_valid_players_packet(ip, 7777, &[(1, b"Warga_Satu", 5, 42)]);

        // Setiap prefix terpotong dari 0 sampai full.len() - 1 harus ditolak aman tanpa panic
        for cut in 0..full.len() {
            assert!(
                parse_detailed_players_response(&full[..cut], Some(&hdr)).is_err(),
                "potongan sepanjang {cut} byte seharusnya ditolak"
            );
        }
    }

    #[test]
    fn rejects_corrupt_and_oversized_detailed_players_packets() {
        let ip = Ipv4Addr::new(127, 0, 0, 1);
        let hdr = build_query_packet(ip, 7777, b'd');

        // Magic rusak
        let mut bad_magic = build_valid_players_packet(ip, 7777, &[]);
        bad_magic[0] = b'X';
        assert!(parse_detailed_players_response(&bad_magic, Some(&hdr)).is_err());

        // Opcode salah ('i' alih-alih 'd')
        let mut bad_op = build_valid_players_packet(ip, 7777, &[]);
        bad_op[10] = b'i';
        assert!(parse_detailed_players_response(&bad_op, Some(&hdr)).is_err());

        // Header port tidak cocok dengan permintaan
        let wrong_port_pkt = build_valid_players_packet(ip, 7778, &[]);
        assert!(parse_detailed_players_response(&wrong_port_pkt, Some(&hdr)).is_err());

        // Jumlah pemain > 100 (batas protokol SA-MP opcode 'd')
        let mut over_100 = hdr.to_vec();
        over_100.extend_from_slice(&101u16.to_le_bytes());
        assert!(parse_detailed_players_response(&over_100, Some(&hdr)).is_err());

        let mut huge_count = hdr.to_vec();
        huge_count.extend_from_slice(&u16::MAX.to_le_bytes());
        assert!(parse_detailed_players_response(&huge_count, Some(&hdr)).is_err());

        // Sisa byte sampah di akhir paket
        let mut trailing = build_valid_players_packet(ip, 7777, &[(2, b"Andi", 1, 20)]);
        trailing.push(0xFF);
        assert!(parse_detailed_players_response(&trailing, Some(&hdr)).is_err());

        // Paket melampaui MAX_PLAYERS_PACKET_BYTES
        let mut oversized = vec![0u8; MAX_PLAYERS_PACKET_BYTES + 16];
        oversized[0..11].copy_from_slice(&hdr);
        assert!(parse_detailed_players_response(&oversized, Some(&hdr)).is_err());
    }
}
