import fs from 'node:fs/promises';
import assert from 'node:assert/strict';

const [,, c99Path, cppPath, wasmPath, outPath] = process.argv;
assert.ok(c99Path && cppPath && wasmPath && outPath, 'usage: node compare_three_way_parity.mjs c99.csv cpp17.csv wasm.csv out.csv');
const tolerance = 1e-5;
const readRows = async p => (await fs.readFile(p, 'utf8')).split(/\r?\n/)
  .filter(line => /^[^,]+,\d+,/.test(line)).map(line => line.split(','));
const c99 = await readRows(c99Path);
const cpp = await readRows(cppPath);
const wasm = await readRows(wasmPath);
assert.equal(c99.length, 60, `expected 60 C99 rows, got ${c99.length}`);
assert.equal(wasm.length, 60, `expected 60 WASM rows, got ${wasm.length}`);
assert.equal(cpp.length, 55, `expected 55 representable C++ rows, got ${cpp.length}`);
const byName = rows => new Map(rows.map(row => [row[0], row]));
const cMap=byName(c99), cppMap=byName(cpp), wasmMap=byName(wasm);
assert.equal(cMap.size,60); assert.equal(cppMap.size,55); assert.equal(wasmMap.size,60);
const fieldsDelta=(a,b)=>{
  assert.equal(a.length,19); assert.equal(b.length,19);
  let max=0;
  for(let i=1;i<19;i++){
    const x=Number(a[i]), y=Number(b[i]);
    assert.ok(Number.isFinite(x)&&Number.isFinite(y),`${a[0]} field ${i} nonfinite`);
    max=Math.max(max,Math.abs(x-y));
  }
  return max;
};
const unsupported=new Set(['ignition_invalid','cranking_invalid','clutch_invalid','launch_invalid','sensorflag_invalid']);
const out=['vector,c99_diagnostic,cpp17_diagnostic,wasm_real_diagnostic,c99_wasm_max_abs_delta,c99_wasm_18_fields,cpp17_c99_max_abs_delta,cpp17_c99_18_fields,cpp17_status,note'];
for(const [name,a] of cMap){
  const w=wasmMap.get(name); assert.ok(w,`${name}: missing WASM row`);
  const cw=fieldsDelta(a,w); assert.ok(cw<=tolerance,`${name}: C99/WASM delta ${cw} exceeds ${tolerance}`);
  const c=cppMap.get(name);
  if(c){const cc=fieldsDelta(a,c);assert.ok(cc<=tolerance,`${name}: C99/C++ delta ${cc} exceeds ${tolerance}`);out.push([name,a[1],c[1],w[1],cw,'PASS',cc,'PASS','PASS',''].join(','));}
  else {assert.ok(unsupported.has(name),`${name}: unexpected C++ omission`);out.push([name,a[1],'N/A',w[1],cw,'PASS','N/A','N/A','NOT_REPRESENTABLE','C++ API encodes these raw integer flags as bool'].join(','));}
}
assert.equal([...unsupported].filter(n=>!cMap.has(n)).length,0);
await fs.writeFile(outPath,out.join('\n')+'\n');
console.log(`C99_WASM_PARITY=PASS vectors=${c99.length} fields=18 tolerance=${tolerance}`);
console.log(`C99_CPP17_PARITY=PASS comparable=${cpp.length} fields=18 tolerance=${tolerance} raw_bool_vectors_not_representable=${unsupported.size}`);
console.log(`PARITY_MATRIX=${outPath}`);
