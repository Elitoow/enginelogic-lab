import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
const [nativePath, wasmPath] = process.argv.slice(2);
assert.ok(nativePath && wasmPath, 'usage: node compare_numeric_parity.mjs native.csv wasm.csv');
const names = new Set((await fs.readFile(new URL('../../tests/numeric_vectors.csv', import.meta.url), 'utf8')).trim().split(/\r?\n/).slice(1).map(x => x.split(',')[0]));
const rows = async path => (await fs.readFile(path, 'utf8')).split(/\r?\n/).map(x => x.split(',')).filter(x => names.has(x[0]));
const native = await rows(nativePath), wasm = await rows(wasmPath);
assert.equal(native.length, names.size, 'native vector count');
assert.equal(wasm.length, names.size, 'WASM vector count');
const floatFields = new Set([2,3,4,5,6,7,8,17]);
for (let i=0;i<names.size;i++) {
  assert.equal(native[i].length,19,`native field count row ${i}`);
  assert.equal(wasm[i].length,19,`WASM field count row ${i}`);
  assert.equal(native[i][0],wasm[i][0],`vector order row ${i}`);
  for(let j=1;j<19;j++) {
    if(floatFields.has(j)) assert.ok(Math.abs(Number(native[i][j])-Number(wasm[i][j]))<=1e-5,`${native[i][0]} field ${j}: ${native[i][j]} != ${wasm[i][j]}`);
    else assert.equal(Number(native[i][j]),Number(wasm[i][j]),`${native[i][0]} field ${j}`);
  }
}
console.log(`NUMERIC_PARITY=PASS vectors=${names.size} fields=18 tolerance=1e-5`);
