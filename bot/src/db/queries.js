import {
  generateNumericCode,
  isValidBankAccount,
  isValidCharacterName,
  isValidMoneyAmount,
  isValidPhoneNumber,
  isValidSkinId,
  isValidUsername,
  isValidWallet,
} from '../utils/validators.js';

async function withTransaction(pool, fn) {
  const conn = await pool.getConnection();
  try {
    await conn.beginTransaction();
    const res = await fn(conn);
    await conn.commit();
    return res;
  } catch (err) {
    try {
      await conn.rollback();
    } catch {
      // Abaikan error rollback sekunder
    }
    throw err;
  } finally {
    conn.release();
  }
}

async function writeAuditLog(conn, { category, action, targetUserId = null, targetCharId = null, summary }) {
  await conn.execute(
    'INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) VALUES (?, ?, NULL, NULL, ?, ?, ?)',
    [category, action, targetUserId, targetCharId, String(summary).slice(0, 255)]
  );
}

export function createRepository(pool) {
  return {
    // =========================================================================
    // UCP & Discord Link
    // =========================================================================
    async findUcpByDiscordId(discordId) {
      const [users] = await pool.execute(
        'SELECT id, username, role, max_chars, discord_id, verify_code, discord_verified, created_at, last_login_at FROM users WHERE discord_id = ? LIMIT 1',
        [String(discordId)]
      );
      if (users.length === 0) return null;
      const user = users[0];
      const [chars] = await pool.execute(
        'SELECT id, name, skin, cash, bank, bank_account, phone_number, level, faction_id, job_id, is_online FROM characters WHERE user_id = ? ORDER BY id ASC',
        [user.id]
      );
      return { user, characters: chars };
    },

    async registerUcp({ discordId, username }) {
      const cleanName = String(username || '').trim();
      if (!isValidUsername(cleanName)) {
        return { ok: false, error: 'Username UCP harus 3-24 karakter (huruf, angka, underscore).' };
      }

      const verifyCode = generateNumericCode(6);
      return withTransaction(pool, async (conn) => {
        const [byDiscord] = await conn.execute(
          'SELECT id, username FROM users WHERE discord_id = ? LIMIT 1 FOR UPDATE',
          [String(discordId)]
        );
        if (byDiscord.length > 0) {
          return {
            ok: false,
            error: `Akun Discord Anda sudah tertaut dengan UCP **${byDiscord[0].username}**.`,
          };
        }

        const [byName] = await conn.execute(
          'SELECT id FROM users WHERE username = ? LIMIT 1 FOR UPDATE',
          [cleanName]
        );
        if (byName.length > 0) {
          return { ok: false, error: `Username UCP **${cleanName}** sudah digunakan.` };
        }

        const [ins] = await conn.execute(
          'INSERT INTO users (username, password_hash, discord_id, verify_code, discord_verified) VALUES (?, ?, ?, ?, 0)',
          [cleanName, '', String(discordId), verifyCode]
        );

        await writeAuditLog(conn, {
          category: 'discord_ucp',
          action: 'ucp_register',
          targetUserId: ins.insertId,
          summary: `Bot Discord mendaftarkan UCP '${cleanName}' untuk Discord ID ${discordId}`,
        });

        return { ok: true, userId: ins.insertId, username: cleanName, verifyCode };
      });
    },

    async requestPasswordReset({ discordId }) {
      const resetCode = generateNumericCode(6);
      return withTransaction(pool, async (conn) => {
        const [rows] = await conn.execute(
          'SELECT id, username FROM users WHERE discord_id = ? LIMIT 1 FOR UPDATE',
          [String(discordId)]
        );
        if (rows.length === 0) {
          return { ok: false, error: 'Akun Discord Anda belum terdaftar pada UCP mana pun.' };
        }
        const user = rows[0];
        // Tidak mengosongkan password_hash aktif sampai kode dipakai in-game
        await conn.execute(
          'UPDATE users SET reset_code = ?, reset_expires_at = DATE_ADD(NOW(), INTERVAL 15 MINUTE) WHERE id = ?',
          [resetCode, user.id]
        );
        await writeAuditLog(conn, {
          category: 'discord_ucp',
          action: 'ucp_reset_request',
          targetUserId: user.id,
          summary: `Permintaan kode reset sandi (15 menit) untuk UCP '${user.username}' via Discord ID ${discordId}`,
        });
        return { ok: true, username: user.username, resetCode, expiresMinutes: 15 };
      });
    },

    async resendVerifyCode({ discordId }) {
      const [rows] = await pool.execute(
        'SELECT id, username, verify_code, discord_verified FROM users WHERE discord_id = ? LIMIT 1',
        [String(discordId)]
      );
      if (rows.length === 0) {
        return { ok: false, error: 'Akun Discord Anda belum memiliki UCP terdaftar.' };
      }
      const user = rows[0];
      if (user.discord_verified) {
        return { ok: true, alreadyVerified: true, username: user.username, verifyCode: null };
      }
      const code = user.verify_code || generateNumericCode(6);
      if (!user.verify_code) {
        await pool.execute('UPDATE users SET verify_code = ? WHERE id = ?', [code, user.id]);
      }
      return { ok: true, alreadyVerified: false, username: user.username, verifyCode: code };
    },

    // =========================================================================
    // Admin Mutations (WAJIB cek is_online = 0 & tulis audit_logs)
    // =========================================================================
    async adminSetMoney({ charName, wallet, amount, reason, staffTag }) {
      if (!isValidCharacterName(charName)) {
        return { ok: false, error: 'Format nama karakter tidak valid (contoh: Budi_Santoso).' };
      }
      if (!isValidWallet(wallet)) {
        return { ok: false, error: 'Dompet harus berupa `cash` atau `bank`.' };
      }
      if (!isValidMoneyAmount(amount)) {
        return { ok: false, error: 'Nominal uang harus bilangan bulat 0..1.000.000.000.' };
      }

      return withTransaction(pool, async (conn) => {
        const [rows] = await conn.execute(
          'SELECT id, user_id, name, cash, bank, is_online FROM characters WHERE name = ? LIMIT 1 FOR UPDATE',
          [charName.trim()]
        );
        if (rows.length === 0) {
          return { ok: false, error: `Karakter **${charName}** tidak ditemukan.` };
        }
        const ch = rows[0];
        if (ch.is_online !== 0) {
          return {
            ok: false,
            error: `Karakter **${ch.name}** sedang ONLINE. Mutasi uang lewat bot ditolak untuk mencegah data race — gunakan perintah admin in-game.`,
          };
        }

        const before = wallet === 'cash' ? Number(ch.cash) : Number(ch.bank);
        const diff = Math.abs(amount - before);
        const sqlCol = wallet === 'cash' ? 'cash' : 'bank';
        await conn.execute(`UPDATE characters SET ${sqlCol} = ? WHERE id = ?`, [amount, ch.id]);

        const note = `Discord Bot (${staffTag}): ${String(reason || 'Penyesuaian admin').slice(0, 80)}`;
        await conn.execute(
          'INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) VALUES (?, ?, ?, NULL, NULL, ?, 0, ?, ?, ?)',
          ['admin_bot_set', wallet, ch.id, diff, amount, String(staffTag).slice(0, 32), note]
        );

        await writeAuditLog(conn, {
          category: 'economy',
          action: 'bot_setmoney',
          targetUserId: ch.user_id,
          targetCharId: ch.id,
          summary: `${staffTag} mengubah ${wallet} ${ch.name} dari $${before} -> $${amount} (${reason || '-'})`,
        });

        return { ok: true, charName: ch.name, wallet, before, after: amount };
      });
    },

    async adminSetSkin({ charName, skinId, staffTag }) {
      if (!isValidCharacterName(charName)) {
        return { ok: false, error: 'Format nama karakter tidak valid.' };
      }
      if (!isValidSkinId(skinId)) {
        return { ok: false, error: 'ID skin harus 0..311 (kecuali 74).' };
      }

      return withTransaction(pool, async (conn) => {
        const [rows] = await conn.execute(
          'SELECT id, user_id, name, skin, is_online FROM characters WHERE name = ? LIMIT 1 FOR UPDATE',
          [charName.trim()]
        );
        if (rows.length === 0) return { ok: false, error: `Karakter **${charName}** tidak ditemukan.` };
        const ch = rows[0];
        if (ch.is_online !== 0) {
          return { ok: false, error: `Karakter **${ch.name}** sedang ONLINE. Tunggu offline atau ubah in-game.` };
        }
        await conn.execute('UPDATE characters SET skin = ? WHERE id = ?', [skinId, ch.id]);
        await writeAuditLog(conn, {
          category: 'admin',
          action: 'bot_setskin',
          targetUserId: ch.user_id,
          targetCharId: ch.id,
          summary: `${staffTag} mengubah skin ${ch.name} (${ch.skin} -> ${skinId})`,
        });
        return { ok: true, charName: ch.name, before: ch.skin, after: skinId };
      });
    },

    async adminSetPhoneNumber({ charName, phoneNumber, staffTag }) {
      if (!isValidCharacterName(charName)) return { ok: false, error: 'Format nama karakter tidak valid.' };
      if (!isValidPhoneNumber(phoneNumber)) return { ok: false, error: 'Nomor HP harus 4-14 digit angka.' };

      return withTransaction(pool, async (conn) => {
        const [rows] = await conn.execute(
          'SELECT id, user_id, name, phone_number, is_online FROM characters WHERE name = ? LIMIT 1 FOR UPDATE',
          [charName.trim()]
        );
        if (rows.length === 0) return { ok: false, error: `Karakter **${charName}** tidak ditemukan.` };
        const ch = rows[0];
        if (ch.is_online !== 0) {
          return { ok: false, error: `Karakter **${ch.name}** sedang ONLINE.` };
        }
        const [dup] = await conn.execute(
          'SELECT id FROM characters WHERE phone_number = ? AND id <> ? LIMIT 1',
          [phoneNumber.trim(), ch.id]
        );
        if (dup.length > 0) {
          return { ok: false, error: `Nomor HP **${phoneNumber}** sudah digunakan karakter lain.` };
        }
        await conn.execute('UPDATE characters SET phone_number = ? WHERE id = ?', [phoneNumber.trim(), ch.id]);
        await writeAuditLog(conn, {
          category: 'admin',
          action: 'bot_setnumber',
          targetUserId: ch.user_id,
          targetCharId: ch.id,
          summary: `${staffTag} mengubah nomor HP ${ch.name} (${ch.phone_number || '-'} -> ${phoneNumber.trim()})`,
        });
        return { ok: true, charName: ch.name, before: ch.phone_number || '-', after: phoneNumber.trim() };
      });
    },

    async adminSetBankAccount({ charName, bankAccount, staffTag }) {
      if (!isValidCharacterName(charName)) return { ok: false, error: 'Format nama karakter tidak valid.' };
      if (!isValidBankAccount(bankAccount)) return { ok: false, error: 'Nomor rekening harus tepat 8 digit angka.' };

      return withTransaction(pool, async (conn) => {
        const [rows] = await conn.execute(
          'SELECT id, user_id, name, bank_account, is_online FROM characters WHERE name = ? LIMIT 1 FOR UPDATE',
          [charName.trim()]
        );
        if (rows.length === 0) return { ok: false, error: `Karakter **${charName}** tidak ditemukan.` };
        const ch = rows[0];
        if (ch.is_online !== 0) {
          return { ok: false, error: `Karakter **${ch.name}** sedang ONLINE.` };
        }
        const [dup] = await conn.execute(
          'SELECT id FROM characters WHERE bank_account = ? AND id <> ? LIMIT 1',
          [bankAccount.trim(), ch.id]
        );
        if (dup.length > 0) {
          return { ok: false, error: `Nomor rekening **${bankAccount}** sudah digunakan karakter lain.` };
        }
        await conn.execute('UPDATE characters SET bank_account = ? WHERE id = ?', [bankAccount.trim(), ch.id]);
        await writeAuditLog(conn, {
          category: 'admin',
          action: 'bot_setbanknumber',
          targetUserId: ch.user_id,
          targetCharId: ch.id,
          summary: `${staffTag} mengubah rekening ${ch.name} (${ch.bank_account || '-'} -> ${bankAccount.trim()})`,
        });
        return { ok: true, charName: ch.name, before: ch.bank_account || '-', after: bankAccount.trim() };
      });
    },

    async adminRenameUcp({ oldUsername, newUsername, staffTag }) {
      if (!isValidUsername(oldUsername) || !isValidUsername(newUsername)) {
        return { ok: false, error: 'Username UCP lama dan baru harus 3-24 karakter (huruf/angka/_).' };
      }

      return withTransaction(pool, async (conn) => {
        const [rows] = await conn.execute(
          'SELECT id, username FROM users WHERE username = ? LIMIT 1 FOR UPDATE',
          [oldUsername.trim()]
        );
        if (rows.length === 0) return { ok: false, error: `UCP **${oldUsername}** tidak ditemukan.` };
        const user = rows[0];

        const [online] = await conn.execute(
          'SELECT id, name FROM characters WHERE user_id = ? AND is_online <> 0 LIMIT 1',
          [user.id]
        );
        if (online.length > 0) {
          return { ok: false, error: `Karakter **${online[0].name}** dari UCP ini sedang ONLINE.` };
        }

        const [dup] = await conn.execute(
          'SELECT id FROM users WHERE username = ? AND id <> ? LIMIT 1',
          [newUsername.trim(), user.id]
        );
        if (dup.length > 0) {
          return { ok: false, error: `Username UCP **${newUsername}** sudah dipakai.` };
        }

        await conn.execute('UPDATE users SET username = ? WHERE id = ?', [newUsername.trim(), user.id]);
        await writeAuditLog(conn, {
          category: 'admin',
          action: 'bot_renameucp',
          targetUserId: user.id,
          summary: `${staffTag} mengubah nama UCP '${user.username}' -> '${newUsername.trim()}'`,
        });
        return { ok: true, oldUsername: user.username, newUsername: newUsername.trim() };
      });
    },

    async adminRemoveCharacter({ charName, reason, staffTag }) {
      if (!isValidCharacterName(charName)) return { ok: false, error: 'Format nama karakter tidak valid.' };

      return withTransaction(pool, async (conn) => {
        const [rows] = await conn.execute(
          'SELECT id, user_id, name, is_online FROM characters WHERE name = ? LIMIT 1 FOR UPDATE',
          [charName.trim()]
        );
        if (rows.length === 0) return { ok: false, error: `Karakter **${charName}** tidak ditemukan.` };
        const ch = rows[0];
        if (ch.is_online !== 0) {
          return { ok: false, error: `Karakter **${ch.name}** sedang ONLINE. Kick/tunggu offline dulu.` };
        }
        const [txCount] = await conn.execute(
          'SELECT COUNT(*) AS cnt FROM bank_transactions WHERE owner_char_id = ? OR from_char_id = ? OR to_char_id = ?',
          [ch.id, ch.id, ch.id]
        );
        if (Number(txCount[0]?.cnt || 0) > 0) {
          return {
            ok: false,
            error: `Karakter **${ch.name}** memiliki riwayat ledger bank (${txCount[0].cnt} transaksi, FK ON DELETE RESTRICT). Hapus karakter ditolak demi integritas akuntansi.`,
          };
        }

        await conn.execute('DELETE FROM characters WHERE id = ?', [ch.id]);
        await writeAuditLog(conn, {
          category: 'admin',
          action: 'bot_removeic',
          targetUserId: ch.user_id,
          targetCharId: ch.id,
          summary: `${staffTag} menghapus karakter '${ch.name}' (${reason || '-'})`,
        });
        return { ok: true, charName: ch.name };
      });
    },

    async adminRemoveUcp({ username, reason, staffTag }) {
      if (!isValidUsername(username)) return { ok: false, error: 'Format username UCP tidak valid.' };

      return withTransaction(pool, async (conn) => {
        const [rows] = await conn.execute(
          'SELECT id, username, discord_id FROM users WHERE username = ? LIMIT 1 FOR UPDATE',
          [username.trim()]
        );
        if (rows.length === 0) return { ok: false, error: `UCP **${username}** tidak ditemukan.` };
        const user = rows[0];

        const [chars] = await conn.execute(
          'SELECT id, name, is_online FROM characters WHERE user_id = ?',
          [user.id]
        );
        if (chars.some((c) => c.is_online !== 0)) {
          return { ok: false, error: `UCP **${user.username}** memiliki karakter yang sedang ONLINE.` };
        }
        if (chars.length > 0) {
          return {
            ok: false,
            error: `UCP **${user.username}** masih memiliki ${chars.length} karakter aktif. Hapus karakter dulu atau unlink manual.`,
          };
        }

        const [banRows] = await conn.execute(
          'SELECT COUNT(*) AS cnt FROM bans WHERE user_id = ? OR admin_user_id = ?',
          [user.id, user.id]
        );
        if (Number(banRows[0]?.cnt || 0) > 0) {
          return {
            ok: false,
            error: `UCP **${user.username}** tercatat pada tabel moderasi \`bans\` (FK ON DELETE RESTRICT). Penghapusan ditolak.`,
          };
        }

        await conn.execute('DELETE FROM users WHERE id = ?', [user.id]);
        await writeAuditLog(conn, {
          category: 'admin',
          action: 'bot_removeucp',
          targetUserId: user.id,
          summary: `${staffTag} menghapus UCP '${user.username}' (Discord: ${user.discord_id || '-'}) — ${reason || '-'}`,
        });
        return { ok: true, username: user.username };
      });
    },

    // =========================================================================
    // Antrean Log Discord (`discord_log_queue`)
    // =========================================================================
    async fetchPendingLogQueue(limit = 10) {
      const safeLimit = Math.max(1, Math.min(25, Number(limit) || 10));
      const [rows] = await pool.execute(
        `SELECT id, channel_key, title, body, color_hex, attempts, created_at FROM discord_log_queue WHERE status = 'pending' ORDER BY id ASC LIMIT ${safeLimit}`
      );
      return rows;
    },

    async markLogSent(id) {
      await pool.execute(
        "UPDATE discord_log_queue SET status = 'sent', sent_at = NOW(), last_error = NULL WHERE id = ?",
        [id]
      );
    },

    async markLogAttemptFailed(id, attemptsBefore, errorMsg, maxAttempts = 5) {
      const nextAttempts = Number(attemptsBefore || 0) + 1;
      const nextStatus = nextAttempts >= maxAttempts ? 'failed' : 'pending';
      await pool.execute(
        'UPDATE discord_log_queue SET status = ?, attempts = ?, last_error = ? WHERE id = ?',
        [nextStatus, nextAttempts, String(errorMsg || 'Unknown error').slice(0, 160), id]
      );
    },
  };
}
