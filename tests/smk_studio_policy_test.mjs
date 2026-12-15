// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import {readFile} from 'node:fs/promises';
const source = await readFile(new URL('../web/studio/smk37/upgrade-policy.js', import.meta.url), 'utf8');
const {classify, installFrom} = await import('data:text/javascript;base64,' + Buffer.from(source).toString('base64'));
assert.equal(classify('SMK-37 Pro_900').jiant, true);
assert.equal(classify('SMK-37 Elite_909').jiant, true);
assert.equal(classify('SMK-37 Pro_016').jiant, false);
assert.equal(classify('ota-SMK-37 Pro_900').loader, true);
assert.equal(classify('SMK-37 Pro_015'), null);
assert.equal(classify('ota-SMK-37 Pro_016'), null);
assert.equal(classify('FM-1_909'), null);
let calls = 0;
const up = {
  async find(filter) { return ['SMK-37 Pro_900', 'SMK-37 Pro_016'].find(text => filter({text})); },
  async install() {
    const id = await this.find(id => !id.text.startsWith('ota-'));
    calls++;
    if (!id) throw Error('identity changed');
    return id;
  }
};
assert.equal(await installFrom(up, [], '', () => {}, 'SMK-37 Pro_016'), 'SMK-37 Pro_016');
await assert.rejects(installFrom(up, [], '', () => {}, 'SMK-37 Elite_016'), /identity changed/);
assert.equal(calls, 2);
console.log('SMK Studio policy tests passed');
