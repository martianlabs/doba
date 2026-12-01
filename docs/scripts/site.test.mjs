import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import path from 'node:path';
import {build} from './build.mjs';
import {check} from './check.mjs';
import {root,normalizeBase,bounded,route} from './lib.mjs';

test('Orbit builds a complete, reachable site and preserves source examples',async()=>{
  const destination=path.join(root,'out','docs-default-test');
  const {pages,source:revision}=await build({destination});
  assert.ok(pages.length>240,'The full reference and examples must migrate');
  for(const page of pages)for(const block of page.markdown.matchAll(/^```(?:cpp|c\+\+)[^\n]*\n([\s\S]*?)^```/gm)){
    assert.doesNotMatch(block[1],/\[[^\]\n]*\]\(\.\.?\//,`A Markdown link rewrite must not alter C++ lambda parameters in ${page.source}`);
  }
  await check(destination);
  const home=await fs.readFile(path.join(destination,'index.html'),'utf8');
  assert.match(home,/Your protocol/);assert.match(home,/Your transport/);
  assert.match(home,/Bring your own/);
  const protocol=await fs.readFile(path.join(destination,'extend/protocols/index.html'),'utf8');
  assert.match(protocol,/kMaximumLineSize/);assert.match(protocol,/on_processing_turn/);
  assert.ok(protocol.includes(`/blob/${revision.revision}/examples/protocol/custom_protocol/main.cpp`));
  assert.ok(!protocol.includes('github.com/martianlabs/doba/blob/main/'));
  const provenance=JSON.parse(await fs.readFile(path.join(destination,'build-info.json'),'utf8'));
  assert.equal(provenance.source.revision,revision.revision);
  assert.equal(provenance.mode,'preview');
  assert.ok(provenance.snippets.some(item=>item.page==='overview/index.md'&&item.region==='compose-server'));
  const transport=await fs.readFile(path.join(destination,'extend/transports/index.html'),'utf8');
  assert.match(transport,/close_requested_/);assert.match(transport,/turn_after_output_drained/);
  for(const sample of ['common/filesystem','http/v11/file_download']){
    const source=await fs.readFile(path.join(root,'docs/content/examples',sample,'index.md'),'utf8');
    assert.ok(source.includes(`docs/content/examples/${sample} index.md`),'File-backed examples must use a file that survived migration');
    await fs.access(path.join(root,'docs/content/examples',sample,'index.md'));
  }
  await fs.rm(bounded(destination,path.join(root,'out')),{recursive:true,force:true});
});
test('A subpath deployment has working page, anchor, search and asset URLs',async()=>{
  const destination=path.join(root,'out','docs-prefix-test');
  try{
    await build({base:'/doba/',destination});
    await check(destination,{repository:false});
    const index=JSON.parse(await fs.readFile(path.join(destination,'search-index.json'),'utf8'));
    assert.ok(index.every(page=>page.url.startsWith('/doba/')));
  }finally{await fs.rm(bounded(destination,path.join(root,'out')),{recursive:true,force:true});}
});
test('Build destinations and deployment paths stay bounded',()=>{
  assert.throws(()=>bounded(root,path.join(root,'out')));
  assert.throws(()=>normalizeBase('//example.com/'));
  assert.throws(()=>normalizeBase('/../'));
  assert.equal(route('overview/index.md'),'');
  assert.equal(route('reference/server.md'),'reference/server/');
  assert.equal(route('examples/index.md'),'examples/');
});
