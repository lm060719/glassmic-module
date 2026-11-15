// Run after mock_webui.js. Only the in-memory KernelSU bridge is used.
async (page) => {
  const check=(ok,label)=>{if(!ok)throw new Error(label);};
  await page.evaluate(()=>Object.assign(window.__gmState,{live:true,liveSource:'com.example.music',
    liveSession:'123456789012345',mode:1,paused:false,selected:'',positionMs:0,durationMs:0}));
  await page.waitForFunction(()=>document.getElementById('track-name').textContent==='com.example.music');
  check(await page.locator('#seek').isDisabled(),'Live input allowed seek');
  check(await page.locator('#speed').isDisabled()&&await page.locator('#loop').isDisabled(),'Live input allowed speed or loop');
  check(await page.locator('#play').isEnabled(),'Live without a selected file cannot pause');
  const before=await page.evaluate(()=>window.__gmCommands.length);
  await page.locator('#play').click();
  await page.waitForFunction(()=>window.__gmState.paused&&!document.getElementById('play').disabled);
  await page.locator('#play').click();
  await page.waitForFunction(()=>!window.__gmState.paused&&!document.getElementById('play').disabled);
  check(await page.locator('#mix').isEnabled(),'Live mixing unavailable');
  await page.evaluate(()=>Object.assign(window.__gmState,{live:false,liveSource:'',liveSession:'',mode:0,paused:true}));
  await page.waitForFunction(()=>document.getElementById('play').disabled);
  await page.evaluate(()=>Object.assign(window.__gmState,{selected:'music.wav',durationMs:45000,mode:1,paused:false}));
  await page.waitForFunction(()=>!document.getElementById('seek').disabled&&!document.getElementById('speed').disabled);
  check(!await page.locator('#loop').isDisabled(),'File controls did not recover');
  const changes=await page.evaluate(n=>window.__gmCommands.slice(n).filter(c=>!c.endsWith(" 'status'")),before);
  check(changes.length===2&&changes[0].endsWith(" 'pause'")&&changes[1].endsWith(" 'play'"),'Status sync issued unintended commands');
  return {liveWithoutFile:true,pauseResume:true,fileControlsBlocked:true,mixingAvailable:true,disconnectAndFileRecovery:true,noUnintendedCommands:true};
}
