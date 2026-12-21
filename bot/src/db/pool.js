import mysql from 'mysql2/promise';
import { logger } from '../utils/logger.js';

export function createDbPool(dbConfig) {
  return mysql.createPool({
    host: dbConfig.host,
    port: dbConfig.port,
    user: dbConfig.user,
    password: dbConfig.password,
    database: dbConfig.database,
    connectionLimit: dbConfig.connectionLimit,
    waitForConnections: true,
    queueLimit: 0,
    charset: 'utf8mb4',
    timezone: 'Z',
  });
}

export async function verifyDbConnection(pool) {
  const conn = await pool.getConnection();
  try {
    await conn.ping();
    logger.info('DB', 'Koneksi pool MySQL berhasil diverifikasi.');
  } finally {
    conn.release();
  }
}
