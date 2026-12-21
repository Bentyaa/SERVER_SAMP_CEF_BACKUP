import { statusCommand } from './status.js';
import { setmoneyCommand } from './setmoney.js';
import { setskinCommand } from './setskin.js';
import { setnumberCommand } from './setnumber.js';
import { setbanknumberCommand } from './setbanknumber.js';
import { removeicCommand } from './removeic.js';

export const commands = [
  statusCommand,
  setmoneyCommand,
  setskinCommand,
  setnumberCommand,
  setbanknumberCommand,
  removeicCommand,
];

export const commandMap = new Map(commands.map((c) => [c.data.name, c]));
