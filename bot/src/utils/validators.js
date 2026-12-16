import crypto from 'node:crypto';

const USERNAME_RE = /^[A-Za-z0-9_]{3,24}$/;
const CHAR_NAME_RE = /^[A-Z][a-zA-Z0-9]{1,11}_[A-Z][a-zA-Z0-9]{1,11}$/;
const PHONE_RE = /^[0-9]{4,14}$/;
const BANK_ACC_RE = /^[0-9]{8}$/;

export function isValidUsername(username) {
  return typeof username === 'string' && USERNAME_RE.test(username.trim());
}

export function isValidCharacterName(name) {
  if (typeof name !== 'string') return false;
  const trimmed = name.trim();
  return trimmed.length >= 4 && trimmed.length <= 24 && CHAR_NAME_RE.test(trimmed);
}

export function isValidSkinId(skinId) {
  return Number.isInteger(skinId) && skinId >= 0 && skinId <= 311 && skinId !== 74;
}

export function isValidPhoneNumber(phone) {
  return typeof phone === 'string' && PHONE_RE.test(phone.trim());
}

export function isValidBankAccount(account) {
  return typeof account === 'string' && BANK_ACC_RE.test(account.trim());
}

export function isValidWallet(wallet) {
  return wallet === 'cash' || wallet === 'bank';
}

export function isValidMoneyAmount(amount) {
  return Number.isInteger(amount) && amount >= 0 && amount <= 1_000_000_000;
}

export function generateNumericCode(digits = 6) {
  const max = 10 ** digits;
  const min = 10 ** (digits - 1);
  return String(crypto.randomInt(min, max));
}

export function formatMoney(amount) {
  const n = Number(amount) || 0;
  return `$${n.toLocaleString('id-ID')}`;
}
