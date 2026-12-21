import { PermissionFlagsBits } from 'discord.js';

export function isStaffMember(member, staffRoleIds = []) {
  if (!member) return false;
  if (member.permissions?.has?.(PermissionFlagsBits.Administrator)) {
    return true;
  }
  if (!Array.isArray(staffRoleIds) || staffRoleIds.length === 0) {
    return false;
  }
  const cache = member.roles?.cache;
  if (!cache) return false;
  return staffRoleIds.some((roleId) => cache.has(roleId));
}
