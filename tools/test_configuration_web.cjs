const { chromium } = require('playwright');
const fs=require('fs'),assert=require('assert');
// Run with Playwright available through NODE_PATH; uses an isolated Chrome profile.
const root=require('path').resolve(__dirname,'..')+'/';
const html=fs.readFileSync(root+'WaveshareHodiny/ConfigurationPage.h','utf8').match(/R"\w*\(([\s\S]*)\)\w*";/)[1];
const localization=fs.readFileSync(root+'WaveshareHodiny/ConfigurationLocalization.h','utf8').match(/R"\w*\(([\s\S]*)\)\w*";/)[1];
const generated=fs.readFileSync(root+'WaveshareHodiny/local/ConfigurationAssets.h','utf8');
function asset(symbol,source){
  const array=generated.match(new RegExp(symbol+'_GZIP\\[\\].*?\\{([\\s\\S]*?)\\};'))[1];
  const bytes=Buffer.from(array.match(/0x[0-9a-f]{2}/g).map(value=>parseInt(value,16)));
  assert.equal(require('zlib').gunzipSync(bytes).toString(),source,'stale compressed asset');
  return bytes;
}
const compressedHtml=asset('CONFIGURATION_PAGE',html),compressedLocalization=asset('CONFIGURATION_LOCALIZATION_JS',localization);
(async()=>{
// Serve compressed assets over HTTP: Playwright fulfill bypasses content decoding.
const server=require('http').createServer((req,res)=>{
  const script=req.url==='/ui-language.js';
  res.writeHead(200,{'Content-Type':script?'text/javascript':'text/html','Content-Encoding':'gzip'});
  res.end(script?compressedLocalization:compressedHtml);
});
await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
const origin='http://127.0.0.1:'+server.address().port;
const browser=await chromium.launch({headless:true,channel:"chrome"});
const page=await browser.newPage({viewport:{width:1360,height:1000}});const errors=[];page.on('pageerror',e=>errors.push(e.message));
let alarmToggleStatus=200;const alarmToggles=[];
let notificationStatus=200;const notifications=[];
const weatherUnits={
  definitions:{
    "°C":["temperature",1,0],"°F":["temperature",5/9,32],
    "km/h":["wind",1,0],mph:["wind",1.609344,0],
    hPa:["pressure",1,0],Pa:["pressure",0.01,0],inHg:["pressure",33.8638866667,0],
    mm:["rain",1,0],cm:["rain",10,0],in:["rain",25.4,0],
  },
  profiles:{temperature:["°C","°F"],wind:["km/h","mph"],pressure:["hPa","inHg"],rain:["mm","in"],snow:["cm","in"]},
  openMeteo:{temperature_2m:["°C","temperature"],wind_speed_10m:["km/h","wind"],snowfall:["cm","snow"]},
};
const requests=[];let config={ok:true,unitProfile:"metric",weatherUnits,controlSecret:'test-notification-secret',language:'cs',dataSource:'open-meteo',leftSide:{},rightSide:{},metricA:{},metricB:{},dayBrightness:80,nightBrightness:10,clockStyle:'digital',timeFont:'barlow',saveConfirmationId:''};let saves=0,active=0,maxActive=0,saveMode="ok";
await page.route('**/api/**',async route=>{const req=route.request(),url=new URL(req.url());if(url.pathname==='/')return route.fulfill({contentType:'text/html',headers:{'Content-Encoding':'gzip'},body:compressedHtml});if(url.pathname==='/ui-language.js')return route.fulfill({contentType:'text/javascript',headers:{'Content-Encoding':'gzip'},body:compressedLocalization});let data={ok:true};if(url.pathname.endsWith('/notification')){notifications.push(JSON.parse(req.postData()));assert(req.headers()['content-type'].includes('application/json'));await new Promise(r=>setTimeout(r,150));return route.fulfill({status:notificationStatus,contentType:'application/json',body:JSON.stringify(notificationStatus===200?{ok:true}:{ok:false,message:'Displej je vypnutý.'})})}if(url.pathname==='/api/alarms/enabled'){const body=Object.fromEntries(new URLSearchParams(req.postData()));assert.deepEqual(Object.keys(body),['enabled']);alarmToggles.push(body);await new Promise(r=>setTimeout(r,150));if(alarmToggleStatus!==200)return route.fulfill({status:500,contentType:'application/json',body:JSON.stringify({ok:false,message:'Stav budíku se nepodařilo uložit.'})});config.alarmsEnabled=body.enabled==='1';return route.fulfill({contentType:'application/json',body:JSON.stringify({ok:true,alarmsEnabled:config.alarmsEnabled,alarmNext:'test'})});}if(url.pathname==='/api/config'){if(req.method()==='POST'){saves++;const body=Object.fromEntries(new URLSearchParams(req.postData()));assert(Buffer.byteLength(body.openMeteoCity)<64,'city exceeds firmware buffer');config={...config,...body,alarms:JSON.parse(body.alarms||"[]"),alarmsEnabled:config.alarmsEnabled!==false,forecastTemperatureEntityId:body.forecastTemperatureEntity??config.forecastTemperatureEntityId,use12HourFormat:body.use12HourFormat==="1",useFahrenheit:body.unitProfile?body.unitProfile==="american":!!config.useFahrenheit,automaticDayNight:body.automaticDayNight==="1",automaticRadarRotation:body.automaticRadarRotation==="1",radarHatching:body.radarHatching==="1"};for(const side of ["left","right"]){if(body[side+"Preset"]==="auto"){config[side+"Side"]={...config[side+"Side"],preset:"auto",custom:false,name:body[side+"Name"],suffix:""};}}if(saveMode==="lost")return route.abort("failed");if(saveMode==="wrong")config.saveConfirmationId="different";}data=config;}else if(url.pathname.endsWith('/preview')){active++;maxActive=Math.max(maxActive,active);requests.push({url:url.pathname,data:Object.fromEntries(new URLSearchParams(req.postData()))});await new Promise(r=>setTimeout(r,240));active--;}else if(url.pathname==='/api/update-status'){await new Promise(r=>setTimeout(r,2500));data={ok:true,currentVersion:'test',state:'current'};}return route.fulfill({contentType:'application/json',body:JSON.stringify(data)});});
const start=Date.now();await page.goto(origin+'/');await page.locator('#configForm').waitFor({state:'visible'});assert(Date.now()-start<2400,'form blocked by firmware');
console.log('form visible before delayed firmware status');console.log(await page.title());
await page.locator('[data-tab="display"]').click();
await page.locator('#timeFont').selectOption('doto');await page.waitForTimeout(150);await page.locator('#timeFont').selectOption('lcd');
await page.locator('#timeColor').evaluate(el=>{el.value='#123456';el.dispatchEvent(new Event('input',{bubbles:true}));});
await page.waitForTimeout(650);assert.equal(requests.at(-1).data.timeFont,'lcd');assert.equal(requests.at(-1).data.timeColor,'#123456');assert.equal(saves,0);assert.equal(maxActive,1);
await page.locator('#secondDotBrightness').evaluate(el=>{for(let i=0;i<60;i++){el.value=String(i);el.dispatchEvent(new Event('input',{bubbles:true}));}});
await page.locator('#headerSaveButton').click();await page.waitForFunction(()=>!settingsSaving);assert.equal(saves,1);assert.equal(config.timeFont,'lcd');assert.equal(config.secondDotBrightness,'59');assert.equal(config.timeColor,'#123456');
assert.equal(await page.locator('#timeFont').inputValue(),'lcd');assert.equal(await page.locator('#configForm').evaluate(e=>e.inert),false);
// A lost POST response must recover using the durable receipt.
saveMode="lost";await page.locator('#headerSaveButton').click();await page.waitForFunction(()=>!settingsSaving);assert(await page.locator('#saveFeedback').evaluate(el=>el.classList.contains('success')));
// A mismatched receipt must never report success or discard the edited value.
saveMode="wrong";await page.locator('#timeFont').selectOption('doto');await page.locator('#headerSaveButton').click();await page.waitForFunction(()=>!settingsSaving);assert(await page.locator('#saveFeedback').evaluate(el=>el.classList.contains('error')));assert.equal(await page.locator('#timeFont').inputValue(),'doto');
saveMode="ok";await page.locator('#headerSaveButton').click();await page.waitForFunction(()=>!settingsSaving);
await page.locator('input[name="clockStyle"][value="analog"]').check();
assert(await page.locator('#analogBackgroundColor').isVisible());assert.equal(await page.locator('#analogBackgroundColor').inputValue(),'#000a14');
await page.locator('#analogBackgroundColor').fill('#000000');await page.locator('#analogBackgroundColor').dispatchEvent('change');await page.evaluate(()=>flushPreviews());
assert.equal(requests.filter(r=>r.url==='/api/clock-appearance/preview').at(-1).data.analogBackgroundColor,'#000000');
await page.evaluate(()=>saveConfiguration());assert.equal(config.analogBackgroundColor,'#000000');assert.equal(await page.locator('#analogBackgroundColor').inputValue(),'#000000');
const unitProfile=page.locator('#unitProfile');
const separator=page.locator('#decimalSeparator');
assert.equal(await separator.inputValue(),'auto');
assert.deepEqual(await separator.locator('option').allTextContents(),
  ['Automaticky podle jazyka','Čárka (23,5)','Tečka (23.5)']);
await separator.selectOption('dot');
await page.evaluate(()=>flushPreviews());
assert.deepEqual(requests.at(-1),{url:'/api/clock-appearance/preview',data:{compact:'1',decimalSeparator:'dot'}});
assert.equal(config.decimalSeparator,'auto');
assert.equal(await unitProfile.inputValue(),'metric');
await unitProfile.selectOption('american');
await page.evaluate(()=>flushPreviews());
const profilePreview=requests.filter(r=>r.url==='/api/clock-appearance/preview').at(-1);
assert.deepEqual(profilePreview.data,{compact:'1',unitProfile:'american'});
await page.evaluate(()=>saveConfiguration());
assert.equal(config.useFahrenheit,true);
assert.equal(config.decimalSeparator,'dot');
assert.equal(await separator.inputValue(),'dot');
assert.equal(await unitProfile.inputValue(),'american');
await page.locator('input[name="clockStyle"][value="retro-lcd"]').check();
assert(await unitProfile.isVisible());
assert(await separator.isVisible());
await separator.selectOption('comma');
await unitProfile.selectOption('metric');
await page.evaluate(()=>flushPreviews());
assert.equal(requests.filter(r=>r.url==='/api/clock-appearance/preview'&&r.data.clockStyle).at(-1).data.clockStyle,'retro-lcd');
assert.equal(requests.filter(r=>r.url==='/api/clock-appearance/preview'&&r.data.unitProfile).at(-1).data.unitProfile,'metric');
await page.evaluate(()=>saveConfiguration());
assert.equal(config.useFahrenheit,false);
assert.equal(config.decimalSeparator,'comma');
assert.equal(await separator.inputValue(),'comma');
// A refreshed page follows the live preview, a legacy config has no separator.
await page.evaluate(state=>applyAppearanceState({...state,activeDecimalSeparator:"dot"}),config);
assert.equal(await separator.inputValue(),'dot');
assert(await page.evaluate(()=>appearancePreviewDirty));
await page.evaluate(state=>{
  delete state.decimalSeparator;
  applyAppearanceState(state);
},config);
assert.equal(await separator.inputValue(),'auto');
await page.evaluate(state=>applyAppearanceState(state),config);
await separator.selectOption('auto');
await page.evaluate(()=>saveConfiguration());
assert.equal(config.decimalSeparator,'auto');
// Read temperature bounds in the selected unit and submit them in their source units.
const previousConfig=config;
config={...config,unitProfile:"american",useFahrenheit:true,dataSource:"home-assistant",homeAssistantUrl:"http://synthetic.invalid",
  leftSide:{entityId:"sensor.celsius",preset:"temperature"},
  rightSide:{entityId:"sensor.fahrenheit",preset:"temperature"},
  metricA:{entityId:"sensor.temperature_used_as_humidity",preset:"humidity"},
  homeAssistantMetricUnits:["°C","°F","°C",null],
  homeAssistantMetricQuantities:["temperature","temperature","temperature",""],
  leftValueColorScale:[{value:10,color:"#4ccbec"},{value:20.0000019,color:"#32d4ff"}],
  rightValueColorScale:[{value:50,color:"#ffb843"}],
  metricAColorScale:[{value:75,color:"#65c744"}],
  retroProgressSource:0,retroProgressMin:10,retroProgressMax:20};
await page.evaluate(()=>loadConfig());
const leftThreshold=page.locator('[name="leftValueColorValue0"]');
const rightThreshold=page.locator('[name="rightValueColorValue0"]');
const humidityThreshold=page.locator('[name="metricAColorValue0"]');
assert.equal(await leftThreshold.inputValue(),'50');
assert.equal(await rightThreshold.inputValue(),'50');
assert.equal(await humidityThreshold.inputValue(),'75');
assert.equal(await page.locator('#metricAColorScale .threshold-unit').first().textContent(),' (%)');
assert.equal(await page.locator('#leftValueColorScale .threshold-unit').first().textContent(),' (°F)');
assert.equal(await page.locator('#retroProgressMin').inputValue(),'50');
assert.equal(await page.locator('#retroProgressMax').inputValue(),'68');
await unitProfile.selectOption('metric');
assert.equal(await leftThreshold.inputValue(),'10');
assert.equal(await rightThreshold.inputValue(),'10');
await unitProfile.selectOption('american');
await page.locator('[data-tab="values"]').click();
await page.locator('#leftPreset').selectOption('humidity');
assert.equal(await page.locator('#leftSuffix').inputValue(),'%');
assert.equal(await leftThreshold.inputValue(),'10');
assert.equal(await page.locator('#retroProgressMax').inputValue(),'20');
await page.locator('#leftPreset').selectOption('temperature');
assert.equal(await leftThreshold.inputValue(),'50');
assert.equal(await page.locator('#retroProgressMax').inputValue(),'68');
await leftThreshold.fill('59');
await rightThreshold.fill('59');
await page.locator('[data-tab="display"]').click();
await page.locator('#retroProgressMax').fill('77');
await page.evaluate(()=>saveConfiguration());
assert.equal(Number(config.leftValueColorValue0),15);
assert.equal(Number(config.leftValueColorValue1),20.0000019);
assert.equal(Number(config.rightValueColorValue0),59);
assert.equal(Number(config.metricAColorValue0),75);
assert.equal(Number(config.retroProgressMax),25);
await page.locator('[data-tab="values"]').click();
await page.locator('#leftPreset').selectOption('auto');
await page.locator('#rightPreset').selectOption('auto');
assert.equal(await page.locator('#leftName').isEnabled(),true);
assert.equal(await page.locator('#leftName').inputValue(),'');
assert.equal(await page.locator('#leftSuffix').isDisabled(),true);
assert.equal(await page.locator('#leftSuffix').inputValue(),'°F');
assert.equal(await leftThreshold.inputValue(),'50');
await page.locator('#rightName').fill('Teplota u okna');
await page.evaluate(()=>saveConfiguration());
assert.equal(config.leftPreset,'auto');
assert.equal(config.leftName,'');
assert.equal(config.rightPreset,'auto');
assert.equal(config.rightName,'Teplota u okna');
assert.equal(await page.locator('#leftPreset').inputValue(),'auto');
assert.equal(await page.locator('#leftName').inputValue(),'');
assert.equal(await page.locator('#rightName').inputValue(),'Teplota u okna');
config={...previousConfig,unitProfile:"american",useFahrenheit:true,retroProgressSource:0,retroProgressMin:10,retroProgressMax:25};
await page.evaluate(()=>loadConfig());
await page.locator('[data-tab="display"]').click();
assert.equal(await page.locator('#retroProgressMax').inputValue(),'77');
await page.locator('#retroProgressMin').fill('41');
await page.evaluate(()=>saveConfiguration());
assert.equal(Number(config.retroProgressMin),5);
// HA Auto recognizes wind, pressure and precipitation from the entity metadata.
config={...previousConfig,unitProfile:"legacy",useFahrenheit:true,dataSource:"home-assistant",
  homeAssistantUrl:"http://synthetic.invalid",
  leftSide:{entityId:"sensor.wind",preset:"auto"},
  rightSide:{entityId:"sensor.pressure",preset:"pressure"},
  metricA:{entityId:"sensor.rain",preset:"auto"},
  homeAssistantMetricUnits:["mph","Pa","mm",null],
  homeAssistantMetricQuantities:["wind","pressure","rain",""],
  leftValueColorScale:[{value:10,color:"#4ccbec"}],
  rightValueColorScale:[{value:101300,color:"#ffb843"}],
  metricAColorScale:[{value:25.4,color:"#65c744"}],
  retroProgressSource:1,retroProgressMin:100000,retroProgressMax:105000};
await page.evaluate(()=>loadConfig());
assert.equal(await unitProfile.inputValue(),'legacy');
assert.equal(await unitProfile.locator('option').first().textContent(),'Neměnit jednotky (°F)');
assert.equal(await leftThreshold.inputValue(),'10');
assert.equal(await rightThreshold.inputValue(),'101300');
await page.evaluate(()=>saveConfiguration());
assert.equal(config.unitProfile,'legacy');
assert.equal(config.useFahrenheit,true);
await unitProfile.selectOption('american');
assert.equal(await leftThreshold.inputValue(),'10');
assert.equal(await humidityThreshold.inputValue(),'1');
assert(Math.abs(Number(await rightThreshold.inputValue())-29.914)<0.001);
assert(Math.abs(Number(await page.locator('#retroProgressMin').inputValue())-29.52998)<0.001);
await unitProfile.selectOption('metric');
assert.equal(await leftThreshold.inputValue(),'16.09344');
assert.equal(await rightThreshold.inputValue(),'1013');
assert.equal(await humidityThreshold.inputValue(),'25.4');
await page.evaluate(()=>saveConfiguration());
assert.equal(Number(config.leftValueColorValue0),10);
assert.equal(Number(config.rightValueColorValue0),101300);
assert.equal(Number(config.metricAColorValue0),25.4);
assert.equal(Number(config.retroProgressMin),100000);
// Retro LCD shares the same profile when switching between Open-Meteo and TMEP.
const weatherSlots=[
  {value:"wind_speed_10m",name:"VÍTR"},
  {value:"snowfall",name:"SNÍH"},
  {source:"tmep",tmepSensorId:"42",tmepField:"tlak",unit:"Pa",name:"TLAK"},
];
for(const [slot,nativeMax,expected] of [[0,16.09344,10],[1,2.54,1],[2,100000,29.52998]]){
  config={...previousConfig,unitProfile:"american",useFahrenheit:true,openMeteoSlots:weatherSlots,
    retroProgressSource:slot,retroProgressMin:0,retroProgressMax:nativeMax};
  await page.evaluate(()=>loadConfig());
  assert(Math.abs(Number(await page.locator('#retroProgressMax').inputValue())-expected)<0.001);
  await page.evaluate(()=>saveConfiguration());
  assert.equal(Number(config.retroProgressMax),nativeMax);
}
config={...previousConfig};
await page.evaluate(()=>loadConfig());
// Style changes share the same queue and cannot reset newer local selections.
await page.locator('input[name="clockStyle"][value="analog"]').check();await page.waitForTimeout(150);await page.locator('input[name="clockStyle"][value="digital"]').check();await page.waitForTimeout(600);assert.equal(await page.locator('input[name="clockStyle"]:checked').inputValue(),'digital');assert.equal(maxActive,1);
await page.locator('#headerSaveButton').click();await page.waitForFunction(()=>!settingsSaving);
assert.equal(await page.locator('input[name="clockStyle"]').count(),3);
assert.equal(await page.locator('input[name="clockStyle"][value="forecast"]').count(),0);
await page.locator('#automaticRadarRotation').check();
for (const id of ['clockDisplaySeconds','forecastDisplaySeconds','radarDisplaySeconds']) {
  await page.locator('#'+id).fill('0');
  assert.equal(await page.locator('#'+id).getAttribute('min'),'0');
}
await page.evaluate(()=>saveConfiguration());
assert.equal(Number(config.forecastDisplaySeconds),0);
assert.equal(Number(config.clockDisplaySeconds),0);
assert.equal(Number(config.radarDisplaySeconds),0);
await page.locator('#forecastDisplaySeconds').fill('37');
await page.evaluate(()=>saveConfiguration());
assert.equal(Number(config.forecastDisplaySeconds),37);
await page.evaluate(()=>{updateRadarAvailability(false)});
assert(await page.locator('#forecastDisplaySeconds').isVisible());
assert.equal(await page.locator('#automaticRadarRotation').isDisabled(),false);
await page.evaluate(()=>applyDeviceLanguage('en'));await page.waitForTimeout(150);
assert(await page.getByText('Show forecast for',{exact:true}).isVisible());
assert(await page.getByText('Weather units',{exact:true}).isVisible());
assert(await page.getByText('Decimal separator',{exact:true}).isVisible());
assert.deepEqual(await separator.locator('option').allTextContents(),
  ['Automatic by language','Comma (23,5)','Dot (23.5)']);
await page.screenshot({path:'/tmp/clock-web-desktop-'+Date.now()+'.png'});
await page.setViewportSize({width:390,height:844});await page.screenshot({path:'/tmp/clock-web-mobile-'+Date.now()+'.png'});
assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth>innerWidth),false);
await page.locator('[data-tab="weather"]').click();
await page.evaluate(()=>{document.getElementById('dataSource').value='home-assistant';updateDataSource();document.getElementById('automaticDayNight').checked=false;});
await page.locator('#forecastTemperatureEntity').fill('sensor.forecast_temperature');
await page.evaluate(()=>saveConfiguration());
assert.equal(config.forecastTemperatureEntityId,'sensor.forecast_temperature');
assert.equal(await page.locator('#forecastTemperatureEntity').inputValue(),'sensor.forecast_temperature');
await page.locator('#forecastTemperatureEntity').fill('');
await page.evaluate(()=>saveConfiguration());
assert.equal(config.forecastTemperatureEntityId,'');

// Geocoder labels must fit the persisted UTF-8 buffer even with diacritics.
const cityCapacity=Number(fs.readFileSync(root+'WaveshareHodiny/ClockConfig.h','utf8').match(/CLOCK_OPEN_METEO_CITY_LENGTH = (\d+)/)[1]);
const longLocation={name:'Spišská Belá',admin2:'Okres Kežmarok',admin1:'Prešovský kraj',country:'Slovensko',country_code:'SK',latitude:49.187,longitude:20.459,timezone:'Europe/Bratislava'};
assert(Buffer.byteLength([longLocation.name,longLocation.admin2,longLocation.admin1,longLocation.country].join(' · '))>=cityCapacity);
await page.evaluate(location=>{applyDeviceLanguage('cs');chooseOpenMeteoLocation(location)},longLocation);
const savedCity=await page.locator('#openMeteoCity').inputValue();
assert(savedCity.startsWith(longLocation.name));assert(Buffer.byteLength(savedCity)<cityCapacity);
assert((await page.locator('#openMeteoFeedback').textContent()).includes(longLocation.admin2));
await page.evaluate(()=>saveConfiguration());
assert.equal(config.openMeteoCity,savedCity);
assert.equal(Number(config.openMeteoLatitude),longLocation.latitude);
assert.equal(Number(config.openMeteoLongitude),longLocation.longitude);
assert.equal(config.timeZone,longLocation.timezone);assert.equal(config.openMeteoCountry,'SK');
assert(await page.locator('#saveFeedback').evaluate(el=>el.classList.contains('success')));
for(const name of ['Brno','a'.repeat(63),'a'.repeat(64),'ě'.repeat(40),'😀'.repeat(20)]){
  const stored=await page.evaluate(name=>storedLocationLabel({name}),name);
  assert(Buffer.byteLength(stored)<cityCapacity);assert(name.startsWith(stored));assert(!stored.includes('�'));
  if(Buffer.byteLength(name)<cityCapacity)assert.equal(stored,name);
}
console.log('long UTF-8 location label saves with exact coordinates and timezone');

// Slovak location chooses SHMU without overwriting the saved Czech source.
await page.evaluate(()=>{applyDeviceLanguage('cs');document.getElementById('radarSource').value='1';chooseOpenMeteoLocation({name:'Bratislava',country_code:'SK',latitude:48.1486,longitude:17.1077,timezone:'Europe/Bratislava'});});
await page.setViewportSize({width:1360,height:1000});
await page.locator('[data-tab="radar"]').click();
assert(await page.locator('#radarSettingsContent').isVisible());
assert(await page.locator('#radarSlovakSource').isVisible());
assert.equal(await page.locator('#radarSource').isVisible(),false);
assert.equal(await page.locator('[data-radar-radius="0"]').innerText(),'SK');
assert.equal(await page.locator('#radarSource').inputValue(),'1');
await page.locator('#tab-radar').screenshot({path:'/private/tmp/sk-radar-web-desktop.png',style:'header,.tab-nav,.footer{visibility:hidden!important}'});
await page.setViewportSize({width:390,height:844});
await page.locator('#tab-radar').screenshot({path:'/private/tmp/sk-radar-web-mobile.png',style:'header,.tab-nav,.footer{visibility:hidden!important}'});
await page.evaluate(()=>{chooseOpenMeteoLocation({name:'Brno',country_code:'CZ',latitude:49.1951,longitude:16.6068,timezone:'Europe/Prague'});});
assert(await page.locator('#radarSource').isVisible());
assert.equal(await page.locator('#radarSlovakSource').isVisible(),false);
assert.equal(await page.locator('#radarSource').inputValue(),'1');
await page.evaluate(()=>{chooseOpenMeteoLocation({name:'Wien',country_code:'AT',latitude:48.2,longitude:16.3,timezone:'Europe/Vienna'});});
assert(await page.locator('#radarUnavailable').isVisible());
assert.equal(await page.locator('#radarSettingsContent').isVisible(),false);
const radarMode=page.locator('#radarMode');
assert(await radarMode.isVisible());
assert.equal(await radarMode.inputValue(),'auto');
await page.evaluate(()=>chooseOpenMeteoLocation({name:'Jelenia Góra',country_code:'PL',latitude:50.89973,longitude:15.72899,timezone:'Europe/Warsaw'}));
await page.evaluate(()=>saveConfiguration());
assert.equal(config.radarMode,'auto');
assert.equal(config.openMeteoCountry,'PL');
assert(await page.locator('#radarPolishSource').isVisible());
assert.equal(await page.locator('#radarSource').isVisible(),false);
assert.equal(await page.locator('#radarUnavailable').isVisible(),false);
assert.equal(await page.locator('[data-radar-radius="0"]').innerText(),'PL');
assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
const polishProduct=page.locator('#radarPolishProduct');
assert.equal(await polishProduct.inputValue(),'cmax');
assert.equal(config.radarPolishProduct,'cmax');
const palettes=page.locator('.radar-scales label');
assert.equal(await palettes.count(),4);
const ramps=()=>page.locator('.radar-scales canvas').evaluateAll(nodes=>nodes.map(c=>c.toDataURL()));
const rampsMax=await ramps();
assert.equal(new Set(rampsMax).size,3);
assert.equal(rampsMax[0],rampsMax[3]);
assert.equal(await page.locator('#radarLegend').inputValue(),'0');
await polishProduct.selectOption('sri');
assert.notEqual((await ramps())[0],rampsMax[0]);
assert((await palettes.first().innerText()).includes('mm/h'));
await palettes.nth(2).click();
assert.deepEqual(await page.locator('#radarLegend option').evaluateAll(nodes=>nodes.map(o=>o.value)),['1','3','2','0']);
assert.deepEqual(await page.locator('#radarLegend option').allTextContents(),
                 ['Vlevo (svisle)','Vpravo (svisle)','Dole (vodorovně)','Vypnutá']);
await page.locator('#radarLegend').selectOption('3');
await page.evaluate(()=>saveConfiguration());
assert.equal(config.radarMode,'auto');
assert.equal(config.radarPolishProduct,'sri');
assert.equal(config.radarLegend,'3');
assert.equal(config.radarPalette,'2');
assert.equal(await polishProduct.inputValue(),'sri');
assert.equal(await page.locator('#radarSource').inputValue(),'1');
const radarPreviews=[];
let liveRadius=0;
await page.route('**/api/radar/*',async route=>{
  const req=route.request();
  if(req.method()==='POST'){
    liveRadius=Number(new URLSearchParams(req.postData()).get('radiusKm'));
    radarPreviews.push(liveRadius);
  }
  await route.fulfill({json:{ok:true,available:config.radarMode==='chmi',savedRadiusKm:Number(config.radarRadiusKm),activeRadiusKm:liveRadius}});
});
await radarMode.selectOption('chmi');
assert(await page.locator('#radarSettingsContent').isVisible());
const radarHatching=page.locator('#radarHatching');
assert.equal(await radarHatching.isChecked(),false);
await page.locator('label[for="radarHatching"]').click();
assert(await radarHatching.isChecked());
assert(await page.locator('#radarSource').isVisible());
assert.equal(await page.locator('#radarSource').inputValue(),'1');
assert.equal(await page.locator('[data-radar-radius="0"]').innerText(),'ČR');
await page.locator('[data-radar-radius="50"]').click();
await page.evaluate(()=>refreshRadarRangeState(true));
assert.deepEqual(radarPreviews,[]);
assert.equal(await page.locator('#radarRadiusKm').inputValue(),'50');
assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
await page.evaluate(()=>saveConfiguration());
assert.equal(config.radarMode,'chmi');
assert.equal(config.radarHatching,true);
assert(await radarHatching.isChecked());
assert.equal(config.radarRadiusKm,'50');
assert.equal(config.openMeteoCountry,'PL');
assert.equal(config.timeZone,'Europe/Warsaw');
assert.equal(Number(config.openMeteoLatitude),50.89973);
assert.equal(Number(config.openMeteoLongitude),15.72899);
assert.equal(await radarMode.inputValue(),'chmi');
await page.locator('[data-radar-radius="25"]').click();
await page.waitForFunction(()=>document.getElementById('radarRadiusKm').value==='25');
assert.deepEqual(radarPreviews,[25]);
await radarMode.selectOption('shmu');
assert(await page.locator('#radarSlovakSource').isVisible());
assert.equal(await page.locator('[data-radar-radius="0"]').innerText(),'SK');
await page.evaluate(()=>chooseOpenMeteoLocation({name:'Sydney',country_code:'AU',latitude:-33.86,longitude:151.21,timezone:'Australia/Sydney'}));
await page.evaluate(()=>saveConfiguration());
assert.equal(config.radarMode,'shmu');
assert.equal(config.radarHatching,true);
assert(await radarHatching.isChecked());
assert(await page.locator('#radarSlovakSource').isVisible());
assert.equal(await page.locator('#radarSource').inputValue(),'1');
await page.evaluate(()=>applyDeviceLanguage('en'));
assert.equal(await page.locator('label[for="radarMode"]').innerText(),'Radar selection');
assert.equal(await page.locator('label[for="radarHatching"]').innerText(),'Hatch areas without data');
assert.equal(await page.locator('#radarMode option[value="shmu"]').textContent(),'SHMU – Slovakia');
assert.equal(await page.locator('#radarMode option[value="imgw"]').textContent(),'IMGW – Poland');
assert.deepEqual(await page.locator('#radarLegend option').allTextContents(),
                 ['Left (vertical)','Right (vertical)','Bottom (horizontal)','Off']);
assert.equal(await page.locator('#radarLegend').inputValue(),'3');
await radarMode.selectOption('imgw');
assert.equal(await polishProduct.inputValue(),'sri');
assert.equal(await page.locator('#radarPolishProduct option[value="sri"]').textContent(),'SRI – surface precipitation');
await page.evaluate(()=>saveConfiguration());
assert.equal(config.radarMode,'imgw');
assert.equal(config.radarPolishProduct,'sri');
assert.equal(config.openMeteoCountry,'AU');
assert(await page.locator('#radarPolishSource').isVisible());
assert.equal(await page.locator('#radarSlovakSource').isVisible(),false);
assert.equal(await page.locator('[data-radar-radius="0"]').innerText(),'PL');
await page.evaluate(()=>applyDeviceLanguage('cs'));
await page.locator('label[for="radarHatching"]').click();
assert.equal(await radarHatching.isChecked(),false);
await page.evaluate(()=>{chooseOpenMeteoLocation({name:'Brno',country_code:'CZ',latitude:49.1951,longitude:16.6068,timezone:'Europe/Prague'});});
assert(await page.locator('#radarPolishSource').isVisible());
await radarMode.selectOption('off');
await page.evaluate(()=>saveConfiguration());
assert.equal(config.radarMode,'off');
assert.equal(config.radarHatching,false);
assert(await radarMode.isVisible());
assert(await page.locator('#radarDisabled').isVisible());
assert.equal(await page.locator('#radarSettingsContent').isVisible(),false);
assert(await page.locator('#radarDisplaySeconds').evaluate(el=>el.parentElement.classList.contains('hidden')));
await radarMode.selectOption('auto');
assert(await page.locator('#radarSource').isVisible());
assert.equal(await page.locator('#radarSource').inputValue(),'1');
await page.evaluate(()=>saveConfiguration());
assert.equal(config.radarMode,'auto');
assert.equal(await radarHatching.isChecked(),false);
// A legacy JSON restore must clear newer choices even on a configured clock.
const legacyRadarConfig={...config};
delete legacyRadarConfig.radarPolishProduct;
delete legacyRadarConfig.radarMode;
delete legacyRadarConfig.radarPalette;
delete legacyRadarConfig.radarLegend;
delete legacyRadarConfig.radarHatching;
await radarMode.selectOption('chmi');
await page.locator('label[for="radarHatching"]').click();
await page.evaluate(()=>saveConfiguration());
assert.equal(config.radarHatching,true);
await page.evaluate(cfg=>importLegacyBackup({config:cfg}),legacyRadarConfig);
assert.equal(config.radarLegend,'0');
assert.equal(config.radarPalette,'0');
assert.equal(config.radarMode,'auto');
assert.equal(config.radarPolishProduct,'cmax');
assert.equal(config.radarHatching,false);
assert.equal(await radarHatching.isChecked(),false);
console.log('PASS: auto, manual CHMI/SHMU/IMGW, off, optional hatching, foreign location, persisted range, previews and localization');
await page.setViewportSize({width:1360,height:1000});

// Notification tester: independent form, matching JSON/URL, delivery and errors.
await page.evaluate(()=>applyDeviceLanguage('cs'));
await page.locator('[data-tab="system"]').click();
await page.setViewportSize({width:1360,height:1000});
const firmwareDesktop=await page.locator('.firmware-grid').evaluate(el=>{const grid=el.getBoundingClientRect(),automatic=el.querySelector('.firmware-auto-control').parentElement.getBoundingClientRect(),time=el.querySelector('.firmware-time-control').getBoundingClientRect(),button=el.querySelector('#checkFirmware').getBoundingClientRect();return{columns:getComputedStyle(el).gridTemplateColumns,grid:{left:grid.left,right:grid.right},automatic:{left:automatic.left,right:automatic.right},time:{left:time.left,right:time.right},button:{left:button.left,right:button.right}}});
assert.equal(firmwareDesktop.columns.split(' ').length,5);assert(firmwareDesktop.automatic.right<firmwareDesktop.time.left);assert(firmwareDesktop.button.right<=firmwareDesktop.grid.right+1);
await page.evaluate(()=>applyFirmwareStatus({currentVersion:'2.0.0',serverVersion:'',state:'checking',message:'Čekám na dokončení jiné síťové operace…',updateAvailable:false,installationSupported:true,busy:true}));
assert(await page.locator('#checkFirmware').isVisible());assert(await page.locator('#checkFirmware').isDisabled());assert.equal(await page.locator('#firmwareFeedback').innerText(),'Čekám na dokončení jiné síťové operace…');
await page.evaluate(()=>applyFirmwareStatus({currentVersion:'1.9.2',serverVersion:'1.9.2',state:'current',message:'Firmware je aktuální.',updateAvailable:false,installationSupported:true,busy:false}));
assert(await page.locator('#checkFirmware').isVisible());assert.equal(await page.locator('#installFirmware').isVisible(),false);assert(await page.locator('#checkFirmware').evaluate(el=>Math.abs(el.getBoundingClientRect().width-el.parentElement.getBoundingClientRect().width)<1));
await page.evaluate(()=>applyFirmwareStatus({currentVersion:'1.9.1',serverVersion:'1.9.2',state:'available',message:'Na serveru je dostupná novější verze.',updateAvailable:true,installationSupported:true,busy:false}));
assert.equal(await page.locator('#checkFirmware').isVisible(),false);assert(await page.locator('#installFirmware').isVisible());assert(await page.locator('#installFirmware').evaluate(el=>Math.abs(el.getBoundingClientRect().width-el.parentElement.getBoundingClientRect().width)<1));
await page.locator('.system-panel>section').first().screenshot({path:'/private/tmp/firmware-layout-desktop.png',style:'header,.tab-nav,.footer{visibility:hidden!important}'});
const savedCount=saves;
await page.locator('#notificationMessage').fill('První řádek\nDruhý "řádek"');
await page.locator('#testNotification').click();
await page.waitForFunction(()=>!document.getElementById('testNotification').disabled);
assert.equal(notifications.length,1);assert.equal(saves,savedCount);
assert.deepEqual(JSON.parse(await page.locator('#notificationJson').inputValue()),notifications[0]);
assert.equal(notifications[0].message,'První řádek\nDruhý "řádek"');
assert.equal(notifications[0].beep,150);assert.equal(notifications[0].durationSeconds,15);
assert.equal(await page.locator('#notificationUrl').inputValue(),origin+'/api/control/test-notification-secret/notification');
assert((await page.locator('#notificationFeedback').innerText()).includes('odeslána'));
await page.locator('#notificationTester').screenshot({path:'/private/tmp/notification-web-desktop.png',style:'header,.tab-nav,.footer{visibility:hidden!important}'});
await page.locator('#notificationBeep').fill('5001');await page.locator('#testNotification').click();
assert.equal(notifications.length,1);
assert.equal(await page.locator('#notificationBeep').evaluate(el=>el.form.id),'notificationTestForm');
assert.equal(await page.locator('#configForm').evaluate(el=>new FormData(el).has('notificationBeep')),false);
await page.locator('#notificationBeep').fill('0');await page.locator('#notificationSeconds').fill('0');
notificationStatus=409;await page.locator('#testNotification').click();await page.waitForFunction(()=>!document.getElementById('testNotification').disabled);
assert((await page.locator('#notificationFeedback').innerText()).includes('vypnutý'));
assert.equal(notifications.at(-1).durationSeconds,0);assert.equal(notifications.at(-1).beep,0);
notificationStatus=200;await page.locator('#testNotification').click();await page.waitForFunction(()=>!document.getElementById('testNotification').disabled);
await page.evaluate(()=>{Object.defineProperty(navigator,'clipboard',{value:undefined,configurable:true});window.copiedNotification='';document.execCommand=command=>{if(command==='copy')window.copiedNotification=document.activeElement.value;return true}});
await page.locator('#copyNotificationJson').click();assert.equal(await page.evaluate(()=>window.copiedNotification),await page.locator('#notificationJson').inputValue());
await page.locator('#copyNotificationUrl').click();assert.equal(await page.evaluate(()=>window.copiedNotification),await page.locator('#notificationUrl').inputValue());
await page.setViewportSize({width:390,height:844});
assert.equal(await page.locator('.firmware-grid').evaluate(el=>getComputedStyle(el).gridTemplateColumns.split(' ').length),1);
assert(await page.locator('#installFirmware').isVisible());assert(await page.locator('#installFirmware').evaluate(el=>Math.abs(el.getBoundingClientRect().width-el.parentElement.getBoundingClientRect().width)<1));
await page.locator('.system-panel>section').first().screenshot({path:'/private/tmp/firmware-layout-mobile.png',style:'header,.tab-nav,.footer{visibility:hidden!important}'});
await page.locator('#notificationTester').screenshot({path:'/private/tmp/notification-web-mobile.png',style:'header,.tab-nav,.footer{visibility:hidden!important}'});
assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
await page.evaluate(()=>applyDeviceLanguage('en'));assert.equal(await page.locator('label[for="notificationMessage"]').innerText(),'Message');
console.log('Notification form, JSON POST, multiline text, validation, error recovery, copy fallback and mobile layout: OK');
// Recurring alarm editor: real controls and saved payload, including invalid input.
await page.evaluate(()=>applyDeviceLanguage('cs'));
await page.setViewportSize({width:1360,height:1000});
await page.locator('[data-tab="alarms"]').click();
await page.locator('#addAlarm').click();
const alarmRow=page.locator('.alarm-row').first();
await alarmRow.locator('.alarm-time').fill('06:35');
await alarmRow.locator('[data-day="4"]').uncheck();
await page.locator('#addAlarm').click();
await page.locator('.alarm-row').nth(1).locator('.alarm-enabled').uncheck();
await page.locator('#headerSaveButton').click();await page.waitForFunction(()=>!settingsSaving);
assert.deepEqual(config.alarms,[{minute:395,days:15,enabled:true},{minute:420,days:31,enabled:false}]);
assert.equal(await page.locator('.alarm-row').count(),2);
for(const input of await alarmRow.locator('.alarm-days input').all())if(await input.isChecked())await input.uncheck();
assert.equal(await alarmRow.locator('.alarm-time').evaluate(el=>el.checkValidity()),false);
const beforeInvalid=saves;await page.locator('#headerSaveButton').click();assert.equal(saves,beforeInvalid);
await alarmRow.locator('[data-day="6"]').check();
assert.equal(await alarmRow.locator('.alarm-time').evaluate(el=>el.checkValidity()),true);
const beforeToggle=saves;const savedAlarms=JSON.stringify(config.alarms);
await page.locator('#alarmsEnabled').uncheck();
await page.waitForFunction(()=>!alarmToggleWork);
assert.equal(config.alarmsEnabled,false);assert.equal(saves,beforeToggle);
assert.equal(JSON.stringify(config.alarms),savedAlarms); // Unsaved row edits stay local.
assert(await page.evaluate(()=>formInputDirty));
assert(await page.locator("#saveFeedback").evaluate(el=>el.classList.contains("dirty")));
alarmToggleStatus=500;await page.locator('#alarmsEnabled').check();await page.waitForFunction(()=>!alarmToggleWork);
assert.equal(await page.locator('#alarmsEnabled').isChecked(),false);
assert(await page.locator('#alarmToggleFeedback').evaluate(el=>el.classList.contains('error')));
alarmToggleStatus=200;await page.locator('#alarmsEnabled').check();await page.waitForFunction(()=>!alarmToggleWork);
assert.equal(config.alarmsEnabled,true);
await page.locator('#headerSaveButton').click();await page.waitForFunction(()=>!settingsSaving);
assert.equal(config.alarmsEnabled,true);
assert.equal(await page.evaluate(()=>formInputDirty),false);
await page.locator('#alarmsEnabled').uncheck();await page.waitForFunction(()=>!alarmToggleWork);
assert.equal(await page.evaluate(()=>formInputDirty),false);
assert.equal(await page.locator('#saveFeedback').evaluate(el=>el.classList.contains('dirty')),false);
alarmToggleStatus=500;await page.locator('#alarmsEnabled').check();await page.waitForFunction(()=>!alarmToggleWork);
assert.equal(await page.locator('#alarmsEnabled').isChecked(),false);
assert.equal(await page.evaluate(()=>formInputDirty),false);
alarmToggleStatus=200;await page.locator('#alarmsEnabled').check();await page.waitForFunction(()=>!alarmToggleWork);
assert.equal(await page.evaluate(()=>formInputDirty),false);
await page.screenshot({path:'/tmp/waveshare-alarms-desktop.png'});
await page.setViewportSize({width:390,height:844});
await page.screenshot({path:'/tmp/waveshare-alarms-mobile.png'});
assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
for(let i=2;i<12;i++)await page.locator('#addAlarm').click();
assert(await page.locator('#addAlarm').isDisabled());
await page.locator('.alarm-remove').last().click();assert.equal(await page.locator('.alarm-row').count(),11);
assert(await page.locator('#addAlarm').isEnabled());
await page.evaluate(()=>applyDeviceLanguage('en'));
assert.equal(await page.locator('#addAlarm').innerText(),'Add alarm');
console.log('PASS: alarms, weekdays, saved state, validation, master switch, 12-alarm limit, mobile layout and translation');
assert.deepEqual(errors,[]);console.log(JSON.stringify({passed:true,previews:requests.length,saves,maxActive,errors}));await browser.close();await new Promise(resolve=>server.close(resolve));
})().catch(e=>{console.error(e);process.exit(1)});
