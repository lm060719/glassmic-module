// Run after mock_webui.js, with the Settings tab visible. No device commands.
async (page) => {
  const check=(ok,label)=>{if(!ok)throw new Error(label);};
  const mix=page.locator('#mix'), mic=page.locator('#mic-level');
  check(!await mix.isChecked()&&await mic.isDisabled(),'Mixing should default off');
  await mix.check();
  await page.waitForFunction(()=>window.__gmState.mix&&!document.getElementById('mic-level').disabled);
  await mic.focus();await mic.press('End');
  await page.waitForFunction(()=>window.__gmState.micLevel===200&&!document.getElementById('mic-level').disabled);
  await mic.press('Home');
  await page.waitForFunction(()=>window.__gmState.micLevel===0&&!document.getElementById('mic-level').disabled);
  // Simulate a setting changed by the APP while the WebUI slider retains focus.
  await page.evaluate(()=>{window.__gmState.micLevel=137;window.__gmState.gainDb=-6;});
  await page.waitForFunction(()=>document.getElementById('mic-level').value==='137'&&document.getElementById('gain').value==='-6');
  check(await page.locator('#mic-level-value').textContent()==='137%','Microphone label out of sync');
  const before=await page.evaluate(()=>window.__gmCommands.length);
  await page.evaluate(()=>{window.__gmState.mix=false;});
  await page.waitForFunction(()=>!document.getElementById('mix').checked&&document.getElementById('mic-level').disabled);
  check(await page.evaluate(n=>window.__gmCommands.slice(n).every(c=>!c.includes("'mix' ")&&!c.includes("'mic-level' ")),before),'Status refresh sent a mutation');
  await page.evaluate(()=>{window.__gmState.clients[0].mixSupported=false;});
  await page.waitForFunction(()=>!document.getElementById('mix-upgrade').hidden);
  await page.evaluate(()=>{window.__gmState.version='0.1.0.9';delete window.__gmState.mixSupported;delete window.__gmState.mix;delete window.__gmState.micLevel;});
  await page.waitForFunction(()=>document.getElementById('mix').disabled);
  check(await mic.isDisabled(),'Old module allowed microphone commands');
  await page.evaluate(()=>{Object.assign(window.__gmState,{version:'0.1.0.10',mixSupported:true,mix:true,micLevel:80});window.__gmState.clients[0].mixSupported=true;});
  await page.waitForFunction(()=>!document.getElementById('mic-level').disabled&&document.getElementById('mix-upgrade').hidden);
  await page.evaluate(()=>{
    const original=window.ksu.exec;window.__gmDisconnect=true;
    window.ksu.exec=(command,options,callback)=>{
      if(window.__gmDisconnect&&command.endsWith(" 'status'"))setTimeout(()=>window[callback](1,JSON.stringify({ok:false,error:'offline'}),''),5);
      else original(command,options,callback);
    };
  });
  await page.waitForFunction(()=>document.getElementById('mix').disabled&&document.getElementById('mic-level').disabled);
  await page.evaluate(()=>window.__gmDisconnect=false);
  await page.waitForFunction(()=>!document.getElementById('mic-level').disabled);
  await page.locator('#language-toggle').click();
  check(await page.getByText('Mix real microphone',{exact:true}).isVisible(),'English mixing translation missing');
  return {defaultOff:true,volumeBounds:true,externalStateSync:true,oldModuleAndClientHints:true,disconnectRecovery:true,english:true};
}
