import { statusCommand } from './status.js';
import { ucpCommand } from './ucp.js';
import { handleregisterCommand } from './handleregister.js';
import { verifikasiwargaCommand } from './verifikasiwarga.js';
import { setmoneyCommand } from './setmoney.js';
import { setskinCommand } from './setskin.js';
import { setnumberCommand } from './setnumber.js';
import { setbanknumberCommand } from './setbanknumber.js';
import { renameucpCommand } from './renameucp.js';
import { removeicCommand } from './removeic.js';
import { removeucpCommand } from './removeucp.js';

export const commands = [
  statusCommand,
  ucpCommand,
  handleregisterCommand,
  verifikasiwargaCommand,
  setmoneyCommand,
  setskinCommand,
  setnumberCommand,
  setbanknumberCommand,
  renameucpCommand,
  removeicCommand,
  removeucpCommand,
];

export const commandMap = new Map(commands.map((c) => [c.data.name, c]));
