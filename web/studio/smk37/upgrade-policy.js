// SPDX-License-Identifier: GPL-3.0-only
// The USB identity does not expose whether a JIANT build can write flash.
// Treat running JIANT builds conservatively until a capability query exists.
export function classify(text) {
  const match = /^(ota-)?(SMK-37 (?:Elite|Pro))_(\d+)$/.exec(text);
  if (!match) return null;
  const [, loader, model, version] = match;
  if (loader ? version !== '900' : version !== '016' && !/^9\d\d$/.test(version)) return null;
  return {model, loader: Boolean(loader), id:text, jiant: !loader && version !== '016'};
}

export const runningJiantMessage =
  'Este teclado ya ejecuta JIANT. Las versiones SMK RAM-only no permiten iniciar M-UPGRADE desde JIANT. ' +
  'Para cambiar de versión o volver a M-VAVE usá JIANT SMK Rescue, la app de Android de esta misma página.';

// Revalidate the identity at the actual start of the transfer.
export async function installFrom(up, image, product, step, expected) {
  const find = up.find.bind(up);
  up.find = (filter, options) => {
    up.find = find;
    return find(id => id.text === expected && (!filter || filter(id)), options);
  };
  try { return await up.install(image, product, step); }
  finally { up.find = find; }
}
