use serde::Serialize;
use std::net::{IpAddr, Ipv4Addr, SocketAddr, ToSocketAddrs, UdpSocket};
use std::time::{Duration, Instant};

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

fn read_u16_le(buf: &[u8], offset: &mut usize) -> Option<u16> {
    if *offset + 2 > buf.len() {
        return None;
    }
    let val = u16::from_le_bytes([buf[*offset], buf[*offset + 1]]);
    *offset += 2;
    Some(val)
}

fn read_u32_len_string(buf: &[u8], offset: &mut usize) -> Option<String> {
    if *offset + 4 > buf.len() {
        return None;
    }
    let len = u32::from_le_bytes([
        buf[*offset],
        buf[*offset + 1],
        buf[*offset + 2],
        buf[*offset + 3],
    ]) as usize;
    *offset += 4;
    if *offset + len > buf.len() {
        return None;
    }
    let s = String::from_utf8_lossy(&buf[*offset..*offset + len]).to_string();
    *offset += len;
    Some(s)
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

    let addr_v4 = match (host, port).to_socket_addrs() {
        Ok(mut iter) => iter.find_map(|sa| match sa {
            SocketAddr::V4(v4) => Some(v4),
            SocketAddr::V6(_) => None,
        }),
        Err(_) => None,
    };

    let Some(target) = addr_v4 else {
        return offline;
    };

    let Ok(socket) = UdpSocket::bind(SocketAddr::new(IpAddr::V4(Ipv4Addr::UNSPECIFIED), 0)) else {
        return offline;
    };
    let _ = socket.set_read_timeout(Some(Duration::from_millis(1200)));
    let _ = socket.set_write_timeout(Some(Duration::from_millis(1200)));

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

#[cfg(test)]
mod tests {
    use super::*;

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
}
