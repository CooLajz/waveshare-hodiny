#include <cassert>
#include "../WaveshareHodiny/ClockStyleAutosave.h"
#include <cstdio>
#include <vector>
#include "backup_test_support/esp_heap_caps.h"
#include "backup_test_support/Preferences.h"
#include "../WaveshareHodiny/ConfigurationBackup.h"
#include "../WaveshareHodiny/ClockConfig.h"
#include "../WaveshareHodiny/ClockBackground.h"

// Linked only by this host harness, never present in firmware.
void settingsStoreTestReset();
bool clockTimezoneSupported(const char *name) {
  return !strcmp(name, "Europe/Prague") || !strcmp(name, "America/New_York");
}
uint32_t checksum(const void *data,size_t length){uint32_t h=2166136261u;const auto*p=static_cast<const uint8_t*>(data);while(length--){h^=*p++;h*=16777619u;}return h;}

void testLegacyRadarBackup(const std::vector<uint8_t> &record) {
  fakeNvs::values.clear();
  settingsStoreTestReset();
  assert(settingsStoreBegin());
  ClockConfig config;
  clockConfigApplyDefaults(config);
  config.radarMode = CLOCK_RADAR_CHMI;
  config.radarHatching = 1;
  assert(clockConfigSave(config));

  // Build an authenticated schema 33 backup without modifying the destination.
  SettingsPreferences prefs;
  assert(settingsTransactionBegin());
  assert(prefs.begin("clock-config", false));
  assert(prefs.putBytes("config", record.data(), record.size()) == record.size());
  assert(prefs.begin("web-mode") && prefs.putUChar("mode", 2) == 1);
  assert(prefs.begin("control-api") && prefs.putString("secret", "0123456789abcdef0123456789abcdef") == 32);
  uint8_t snapshot[SETTINGS_IMAGE_CAPACITY];
  size_t size = 0;
  assert(settingsExport(snapshot, sizeof(snapshot), size));
  settingsTransactionAbort();
  BackupMetadata meta;
  strcpy(meta.firmware, "2.1.2");
  meta.configSchema = 33;
  char file[BACKUP_FILE_CAPACITY];
  assert(backupEncrypt(snapshot, size, "synthetic-password", meta, file, sizeof(file)));
  assert(clockConfigLoad(config) && config.radarHatching);
  BackupMetadata header;
  assert(backupDecrypt(file, strlen(file), "synthetic-password", header, snapshot, sizeof(snapshot), size));
  assert(header.configSchema == 33 && clockConfigSchemaSupported(header.configSchema));
  assert(settingsImport(snapshot, size));
  assert(prefs.begin("clock-config", true));
  std::vector<uint8_t> imported(record.size());
  assert(prefs.getBytes("config", imported.data(), imported.size()) == imported.size());
  assert(imported == record);
  assert(clockConfigDecodeRecord(imported.data(), imported.size(), config) && clockConfigValidate(config));
  assert(config.radarMode == CLOCK_RADAR_AUTO && !config.radarHatching);
  assert(clockConfigSave(config));
  assert(clockConfigLoad(config));
  assert(config.radarMode == CLOCK_RADAR_AUTO && !config.radarHatching);
  assert(settingsTransactionCommit());
  settingsStoreTestReset();
  assert(settingsStoreBegin() && clockConfigLoad(config));
  assert(config.radarMode == CLOCK_RADAR_AUTO && !config.radarHatching);
  puts("PASS: encrypted legacy restore resets radar overrides, including after reboot");
}

void testMigration() {
  const ClockBackgroundOptions backgroundDefaults;
  assert(backgroundDefaults.present == 0);
  assert(backgroundDefaults.enabled == 0);
  ClockConfig current; clockConfigApplyDefaults(current);
  strcpy(current.homeAssistantToken,"synthetic-test-token");
  const struct { uint32_t schema; size_t prefix; } cases[] = {
      {20,2096},{24,2108},{25,2108},{26,2108},{27,2452},{28,2688},{29,2752},{30,2884},
      {31,2888},{32,2892},{33,2952},{34,2952}};
  for(auto test:cases){
    std::vector<uint8_t> record(test.prefix+12);
    uint32_t magic=0x57484346;memcpy(record.data(),&magic,4);memcpy(record.data()+4,&test.schema,4);
    memcpy(record.data()+8,&current,test.prefix);memcpy(record.data()+8,&test.schema,4);
    if (test.schema >= 31) {
      record[8 + offsetof(ClockConfig, radarPalette)] = 0xff;
      record[8 + offsetof(ClockConfig, radarLegend)] = 0xff;
    }
    if (test.schema >= 32 && test.schema < 34) {
      // Older versions did not validate these reserved bytes.
      record[8 + offsetof(ClockConfig, radarMode)] = 0xff;
      record[8 + offsetof(ClockConfig, radarHatching)] = 0xff;
      record[8 + offsetof(ClockConfig, radarPolishProduct)] = 0xff;
    }
    if (test.schema == 34)
      record[8 + offsetof(ClockConfig, radarPolishProduct)] = 0xff;
    if(test.schema==25)record[8+2106]=1;
    uint32_t hash=checksum(record.data()+8,test.prefix);memcpy(record.data()+8+test.prefix,&hash,4);
    const auto before=fakeNvs::values;
    ClockConfig decoded;assert(clockConfigDecodeRecord(record.data(),record.size(),decoded));
    assert(decoded.schemaVersion==CLOCK_CONFIG_SCHEMA_VERSION);assert(!decoded.forecastTemperatureEntityId[0]);assert(decoded.forecastDisplaySeconds==20);assert(!strcmp(decoded.homeAssistantToken,"synthetic-test-token"));
    if(test.schema==25)assert(decoded.language==CLOCK_LANGUAGE_ENGLISH);
    assert(decoded.radarMode == CLOCK_RADAR_AUTO);
    assert(!decoded.radarLegend && !decoded.radarPalette);
    assert(!decoded.radarHatching && decoded.radarPolishProduct == CLOCK_IMGW_CMAX);
    assert(fakeNvs::values==before); // Decoder must be pure, including migrations.
    if (test.schema == 33) testLegacyRadarBackup(record);
    record[12]^=1;assert(!clockConfigDecodeRecord(record.data(),record.size(),decoded));
  }
  uint8_t invalid[16]={};ClockConfig decoded;assert(!clockConfigDecodeRecord(invalid,sizeof(invalid),decoded));
  current.metricAColorScale.count=2;current.metricAColorScale.points[0]={1.0001f,0xffffff};current.metricAColorScale.points[1]={1.0002f,0};
  assert(clockConfigValidate(current));current.metricAColorScale.points[1].value=1.0001f;assert(!clockConfigValidate(current));
  puts("PASS: all supported migrations, checksum rejection, no migration writes, precise scales");
}

void testStorage(){
  fakeNvs::values.clear();settingsStoreTestReset();
  fakeNvs::values["nvs/wifi/ssid"]={'u','n','c','h','a','n','g','e','d',0};
  Preferences legacy;legacy.begin("web-mode",false,"clockcfg");legacy.putUChar("mode",1);
  assert(settingsStoreBegin());SettingsPreferences mode;assert(mode.begin("web-mode"));assert(mode.getUChar("mode")==1);
  assert(mode.putUChar("mode",0)==1);
  ClockBackgroundOptions background; background.present=1; background.enabled=0; background.opacity=80; background.clockOnly=1;
  SettingsPreferences bg; assert(bg.begin("clock-bg"));
  assert(bg.putBytes("options", &background, sizeof(background)) == sizeof(background));
  const auto baseline=fakeNvs::values;
  for(auto fault:{fakeNvs::SlotWrite,fakeNvs::SlotRead,fakeNvs::SelectorWrite,fakeNvs::PowerAfterSlot,fakeNvs::PowerAfterSelector}){
    settingsStoreTestReset();fakeNvs::values=baseline;fakeNvs::fault=fakeNvs::None;assert(settingsStoreBegin());
    assert(settingsTransactionBegin());SettingsPreferences p;p.begin("web-mode");p.putUChar("mode",2);
    SettingsPreferences receipt;receipt.begin("save-state");receipt.putString("receipt","0123456789abcdef0123456789abcdef");
    ClockBackgroundOptions changed=background; changed.slot=1; changed.enabled=1; changed.opacity=25;
    assert(bg.putBytes("options", &changed, sizeof(changed)) == sizeof(changed));
    fakeNvs::fault=fault;fakeNvs::slotWritten=false;
    try{assert(!settingsTransactionCommit());}catch(const std::runtime_error&){}
    fakeNvs::fault=fakeNvs::None;settingsStoreTestReset();assert(settingsStoreBegin());p.begin("web-mode");receipt.begin("save-state");
    assert(p.getUChar("mode")== (fault==fakeNvs::PowerAfterSelector?2:0));
    ClockBackgroundOptions restored;
    assert(bg.getBytes("options", &restored, sizeof(restored)) == sizeof(restored));
    const auto &expected=fault==fakeNvs::PowerAfterSelector?changed:background;
    assert(memcmp(&restored, &expected, sizeof(restored)) == 0);
    assert(receipt.getString("receipt").empty()==(fault!=fakeNvs::PowerAfterSelector));
    assert(fakeNvs::values.at("nvs/wifi/ssid")==baseline.at("nvs/wifi/ssid"));
  }
  fakeNvs::fault=fakeNvs::None;settingsStoreTestReset();fakeNvs::values=baseline;assert(settingsStoreBegin());
  uint8_t bad[]={255,1,0,1};assert(!settingsImport(bad,sizeof(bad)));
  // Replacement has no target inheritance: absent credential remains absent.
  uint8_t replacement[]={26,1,0,1};assert(settingsImport(replacement,sizeof(replacement)));assert(settingsTransactionCommit());
  SettingsPreferences receipt;receipt.begin("save-state");assert(receipt.getString("receipt").empty());
  puts("PASS: atomic multi-key writes, power loss before/after selector, readback failure, receipt reboot, Wi-Fi untouched");
}

void testCrypto(){
  assert(!backupPasswordValid("1234567"));assert(backupPasswordValid("12345678"));
  assert(backupPasswordValid("ěščřžýáí"));assert(!backupPasswordValid("1234567\n"));
  assert(!backupPasswordValid("1234567\xc0\xaf"));
  BackupMetadata meta;strcpy(meta.firmware,"1.8.1");meta.configSchema=29;meta.createdAt=1788888888;
  uint8_t plain[]={0,1,2,3,255,0,55};char file[BACKUP_FILE_CAPACITY],second[BACKUP_FILE_CAPACITY];
  assert(backupEncrypt(plain,sizeof(plain),"synthetic-password",meta,file,sizeof(file)));
  assert(backupEncrypt(plain,sizeof(plain),"synthetic-password",meta,second,sizeof(second)));
  assert(strcmp(file,second));assert(strstr(file,"firmwareVersion\":\"1.8.1"));
  assert(strstr(file,"\"iterations\":10000"));
  uint8_t decoded[SETTINGS_IMAGE_CAPACITY];size_t length=0;BackupMetadata read;
  assert(backupDecrypt(file,strlen(file),"synthetic-password",read,decoded,sizeof(decoded),length));
  assert(length==sizeof(plain)&&!memcmp(plain,decoded,length));assert(read.configSchema==29);
  assert(!backupDecrypt(file,strlen(file),"wrong-password",read,decoded,sizeof(decoded),length));
  char *schema=strstr(file,"configSchema\":29");assert(schema);schema[15]='8';
  assert(!backupDecrypt(file,strlen(file),"synthetic-password",read,decoded,sizeof(decoded),length));schema[15]='9';
  strcpy(file,second);file[strlen(file)-5]^=1;
  assert(!backupDecrypt(file,strlen(file),"synthetic-password",read,decoded,sizeof(decoded),length));
  assert(!backupDecrypt(second,strlen(second)-4,"synthetic-password",read,decoded,sizeof(decoded),length));
  // Changing the work factor must not invalidate older, authentic test files.
  meta.kdfIterations=600000;
  assert(backupEncrypt(plain,sizeof(plain),"synthetic-password",meta,file,sizeof(file)));
  assert(backupDecrypt(file,strlen(file),"synthetic-password",read,decoded,sizeof(decoded),length));
  assert(read.kdfIterations==600000 && length==sizeof(plain));
  char *iterations=strstr(file,"iterations\":600000");assert(iterations);iterations[12]='9';
  assert(!backupDecrypt(file,strlen(file),"synthetic-password",read,decoded,sizeof(decoded),length));
  // Independent Python/Node interoperability check reads synthetic fixtures only.
  FILE *out=fopen("/tmp/waveshare-backup-crypto-fixture.whbackup","wb");assert(out);fwrite(second,1,strlen(second),out);fclose(out);
  puts("PASS: AES-GCM round trip, random salt/nonce, password limits, wrong password, authenticated header, corruption and truncation");
}

void testCorruptStoreRecovery() {
  fakeNvs::values.clear(); settingsStoreTestReset(); assert(settingsStoreBegin());
  SettingsPreferences mode;mode.begin("web-mode");assert(mode.putUChar("mode",1)==1);
  ClockConfig config;
  clockConfigApplyDefaults(config);
  config.dayBrightness = 64;
  assert(clockConfigSave(config));
  uint8_t image[SETTINGS_IMAGE_CAPACITY];size_t length;assert(settingsExport(image,sizeof(image),length));
  const unsigned active=(fakeNvs::values.at("clockcfg/settings-v1/commit")[0]&1);
  fakeNvs::values.at("clockcfg/settings-v1/slot"+std::to_string(active))[36]^=1;
  settingsStoreTestReset();assert(!settingsStoreBegin());
  assert(!settingsTransactionBegin()); // Ordinary saves cannot overwrite corrupt storage.
  assert(mode.putUChar("mode", 2) == 0);
  const auto corrupt=fakeNvs::values;

  const ClockBackgroundOptions background;
  const char *receiptId = "0123456789abcdef0123456789abcdef";
  const auto stageRestore = [&] {
    assert(settingsImport(image, length));
    assert(mode.begin("web-mode", true) && mode.getUChar("mode") == 1);
    ClockConfig restored;
    ClockAppearanceConfig appearance;
    assert(clockConfigLoad(restored) && restored.dayBrightness == 64);
    assert(clockAppearanceLoad(appearance));
    SettingsPreferences preferences;
    assert(preferences.begin("clock-bg"));
    assert(preferences.putBytes("options", &background, sizeof(background)) == sizeof(background));
    assert(clockConfigSave(restored));
    assert(clockAppearanceSave(appearance));
    assert(preferences.begin("save-state"));
    assert(preferences.putString("receipt", receiptId) == strlen(receiptId));
    assert(fakeNvs::values == corrupt);
  };
  stageRestore();
  settingsTransactionAbort();
  assert(fakeNvs::values==corrupt);assert(!settingsStoreBegin());

  stageRestore();
  fakeNvs::fault = fakeNvs::SlotWrite;
  assert(!settingsTransactionCommit());
  fakeNvs::fault = fakeNvs::None;
  assert(fakeNvs::values == corrupt && !settingsStoreBegin());

  stageRestore();
  assert(settingsTransactionCommit());settingsStoreTestReset();assert(settingsStoreBegin());
  mode.begin("web-mode",true);assert(mode.getUChar("mode")==1);
  assert(clockConfigLoad(config) && config.dayBrightness == 64);
  SettingsPreferences preferences;
  assert(preferences.begin("clock-bg", true));
  ClockBackgroundOptions restoredBackground;
  assert(preferences.getBytes("options", &restoredBackground, sizeof(restoredBackground)) == sizeof(restoredBackground));
  assert(!memcmp(&restoredBackground, &background, sizeof(background)));
  assert(preferences.begin("save-state", true));
  assert(preferences.getString("receipt") == receiptId);
  puts("PASS: corrupt selected slot blocks ordinary saves but permits staging, committing and reloading a complete restore");
}

void testCompleteSnapshot() {
  fakeNvs::values.clear(); settingsStoreTestReset(); assert(settingsStoreBegin());
  ClockConfig source; clockConfigApplyDefaults(source);
  source.dataSource=CLOCK_DATA_SOURCE_HOME_ASSISTANT;
  source.radarSource=CLOCK_RADAR_SOURCE_MAX_Z_MASKED;
  source.radarMode=CLOCK_RADAR_IMGW;
  source.radarPolishProduct=CLOCK_IMGW_SRI;
  source.openMeteoCountry=CLOCK_LOCATION_COUNTRY_POLAND;
  source.radarHatching=1;
  source.radarPalette=CLOCK_PALETTE_SHMU;
  source.radarLegend=CLOCK_LEGEND_RIGHT;
  source.alarms.entries[0]={435,31,1}; source.alarms.entries[11]={510,96,1};
  source.alarms.skippedEpoch=1791781500; source.alarms.lastMinuteKey=66200000;
  strcpy(source.homeAssistantUrl,"http://synthetic.invalid:8123");
  strcpy(source.homeAssistantToken,"synthetic-complete-token");
  strcpy(source.tmepExportKey,"synthetic-tmep-key"); strcpy(source.tmepExportId,"123");
  strcpy(source.forecastTemperatureEntityId,"sensor.forecast_temperature");
  source.leftValue.custom = false;
  strcpy(source.leftValue.preset, "auto");
  source.leftValue.suffix[0] = '\0';
  source.leftSide.name[0] = '\0';
  strcpy(source.leftSide.temperatureEntityId, "sensor.outside");
  strcpy(source.metricA.preset, "auto");
  source.metricA.suffix[0] = '\0';
  strcpy(source.metricA.name, "Venkovní čidlo");
  source.clockDisplaySeconds=0;source.radarDisplaySeconds=0;source.forecastDisplaySeconds=37;
  source.metricAColorScale.count=2;
  source.metricAColorScale.points[0]={1.0001f,0xffffff};
  source.metricAColorScale.points[1]={1.0002f,0};
  ClockAppearanceConfig appearance;assert(appearance.analogBackgroundColor==0x000A14);
  assert(clockAppearanceLoad(appearance) && !appearance.useFahrenheit);
  appearance.analogBackgroundColor=0x234567;appearance.style=CLOCK_STYLE_RETRO_LCD;
  // Emulate an older backup with Fahrenheit and no unit-profile record.
  appearance.unitProfile=WeatherUnitProfile::Legacy;
  appearance.useFahrenheit=true;
  appearance.retroFixedWeekday=true;
  appearance.retroDateFormat=10;
  appearance.use12HourFormat=true;appearance.retroProgressMin=0.0001234567f;
  uint8_t credential[56]={}; uint32_t magic=0x57485058;memcpy(credential,&magic,4);
  for(size_t i=4;i<52;++i)credential[i]=i;
  uint32_t hash=checksum(credential,52);memcpy(credential+52,&hash,4);
  assert(settingsTransactionBegin());assert(clockConfigSave(source));assert(clockAppearanceSave(appearance));
  SettingsPreferences prefs;prefs.begin("web-auth");assert(prefs.putBytes("credential",credential,56)==56);
  assert(prefs.begin("clock-look", true));
  assert(prefs.getBytesLength("decimalDot") == 0);
  prefs.begin("control-api");assert(prefs.putString("secret","0123456789abcdef0123456789abcdef")==32);
  prefs.begin("web-mode");assert(prefs.putUChar("mode",2)==1);assert(settingsTransactionCommit());
  uint8_t snapshot[SETTINGS_IMAGE_CAPACITY];size_t snapshotLength=0;assert(settingsExport(snapshot,sizeof(snapshot),snapshotLength));
  BackupMetadata meta;strcpy(meta.firmware,"1.8.1");meta.configSchema=CLOCK_CONFIG_SCHEMA_VERSION;
  char file[BACKUP_FILE_CAPACITY];assert(backupEncrypt(snapshot,snapshotLength,"synthetic-password",meta,file,sizeof(file)));
  assert(!strstr(file,"synthetic-complete-token")&&!strstr(file,"synthetic-tmep-key"));
  // Destination starts with entirely different settings and no credentials.
  ClockConfig target;clockConfigApplyDefaults(target);assert(clockConfigSave(target));
  // An old image must replace even an explicit override on the destination.
  ClockAppearanceConfig destination;
  destination.decimalSeparator = DecimalSeparator::Dot;
  assert(clockAppearanceSave(destination));
  prefs.begin("web-auth");assert(prefs.remove("credential"));
  uint8_t plain[SETTINGS_IMAGE_CAPACITY];size_t size;BackupMetadata header;
  assert(backupDecrypt(file,strlen(file),"synthetic-password",header,plain,sizeof(plain),size));
  assert(settingsImport(plain,size));ClockConfig restored;assert(clockConfigLoad(restored));assert(!strcmp(restored.forecastTemperatureEntityId,"sensor.forecast_temperature"));assert(restored.forecastDisplaySeconds==37);assert(restored.radarSource==CLOCK_RADAR_SOURCE_MAX_Z_MASKED);assert(restored.clockDisplaySeconds==0&&restored.radarDisplaySeconds==0);
  assert(clockConfigEffectiveRadarSource(restored) == CLOCK_RADAR_SOURCE_IMGW_SRI);
  assert(restored.radarHatching == 1);
  assert(restored.radarPalette == CLOCK_PALETTE_SHMU && restored.radarLegend == CLOCK_LEGEND_RIGHT);
  assert(restored.radarPolishProduct == CLOCK_IMGW_SRI);
  assert(restored.radarMode == CLOCK_RADAR_IMGW && restored.openMeteoCountry == CLOCK_LOCATION_COUNTRY_POLAND);
  assert(!memcmp(&restored.alarms,&source.alarms,sizeof(AlarmSettings)));
  assert(!strcmp(restored.homeAssistantToken,source.homeAssistantToken));
  assert(!strcmp(restored.tmepExportKey,source.tmepExportKey));
  assert(!strcmp(restored.leftValue.preset, "auto") && !restored.leftValue.custom);
  assert(restored.leftSide.name[0] == '\0' && !strcmp(restored.leftSide.temperatureEntityId, "sensor.outside"));
  assert(!strcmp(restored.metricA.preset, "auto") && !strcmp(restored.metricA.name, "Venkovní čidlo"));
  assert(restored.metricAColorScale.points[0].value==source.metricAColorScale.points[0].value);
  ClockAppearanceConfig restoredAppearance;assert(clockAppearanceLoad(restoredAppearance));
  assert(restoredAppearance.decimalSeparator == DecimalSeparator::Automatic);
  assert(restoredAppearance.use12HourFormat&&restoredAppearance.style==CLOCK_STYLE_RETRO_LCD);
  assert(restoredAppearance.useFahrenheit && restoredAppearance.unitProfile==WeatherUnitProfile::Legacy);
  assert(restoredAppearance.retroFixedWeekday);
  assert(restoredAppearance.retroDateFormat==10);
  assert(restoredAppearance.retroProgressMin==appearance.retroProgressMin);assert(restoredAppearance.analogBackgroundColor==0x234567);
  prefs.begin("web-auth",true);uint8_t readCredential[56];assert(prefs.getBytes("credential",readCredential,56)==56);
  assert(!memcmp(credential,readCredential,56));assert(settingsTransactionCommit());
  settingsStoreTestReset();assert(settingsStoreBegin());assert(clockConfigLoad(restored));
  assert(restored.radarHatching == 1);
  assert(restored.radarPalette == CLOCK_PALETTE_SHMU && restored.radarLegend == CLOCK_LEGEND_RIGHT);
  assert(restored.radarPolishProduct == CLOCK_IMGW_SRI);
  assert(restored.radarMode == CLOCK_RADAR_IMGW && restored.openMeteoCountry == CLOCK_LOCATION_COUNTRY_POLAND);
  assert(!memcmp(&restored.alarms,&source.alarms,sizeof(AlarmSettings)));
  assert(!strcmp(restored.homeAssistantToken,source.homeAssistantToken));
  assert(!strcmp(restored.leftValue.preset, "auto") && restored.leftSide.name[0] == '\0');
  assert(!strcmp(restored.metricA.preset, "auto") && !strcmp(restored.metricA.name, "Venkovní čidlo"));
  prefs.begin("web-mode",true);assert(prefs.getUChar("mode")==2);
  assert(clockAppearanceLoad(restoredAppearance));assert(restoredAppearance.analogBackgroundColor==0x234567);assert(restoredAppearance.retroFixedWeekday);
  assert(restoredAppearance.useFahrenheit && restoredAppearance.unitProfile==WeatherUnitProfile::Legacy);
  assert(restoredAppearance.decimalSeparator == DecimalSeparator::Automatic);
  restoredAppearance.unitProfile=WeatherUnitProfile::American;
  restoredAppearance.decimalSeparator = DecimalSeparator::Comma;
  assert(clockAppearanceSave(restoredAppearance));
  restored.radarMode = CLOCK_RADAR_SHMU;  // Manual SK overrides the saved PL location.
  restored.radarHatching = 0;
  assert(clockConfigSave(restored));
  assert(settingsExport(snapshot,sizeof(snapshot),snapshotLength));
  assert(backupEncrypt(snapshot,snapshotLength,"synthetic-password",meta,file,sizeof(file)));
  restored.radarPolishProduct = CLOCK_IMGW_CMAX;
  restored.radarMode = CLOCK_RADAR_OFF;
  restored.radarHatching = 1;
  assert(clockConfigSave(restored));
  restoredAppearance.unitProfile=WeatherUnitProfile::Metric;
  restoredAppearance.decimalSeparator = DecimalSeparator::Dot;
  assert(clockAppearanceSave(restoredAppearance));
  settingsStoreTestReset();
  assert(clockAppearanceLoad(restoredAppearance));
  assert(restoredAppearance.decimalSeparator == DecimalSeparator::Dot);
  assert(backupDecrypt(file,strlen(file),"synthetic-password",header,plain,sizeof(plain),size));
  assert(settingsImport(plain,size));assert(clockAppearanceLoad(restoredAppearance));
  assert(restoredAppearance.unitProfile==WeatherUnitProfile::American && restoredAppearance.useFahrenheit);
  assert(restoredAppearance.decimalSeparator == DecimalSeparator::Comma);
  assert(restoredAppearance.retroProgressMin==appearance.retroProgressMin);
  assert(clockConfigLoad(restored));
  assert(!restored.radarHatching && restored.radarPolishProduct == CLOCK_IMGW_SRI);
  assert(restored.radarMode == CLOCK_RADAR_SHMU && restored.openMeteoCountry == CLOCK_LOCATION_COUNTRY_POLAND);
  assert(clockConfigEffectiveRadarSource(restored) == CLOCK_RADAR_SOURCE_SHMU);
  assert(restored.metricAColorScale.points[0].value==source.metricAColorScale.points[0].value);
  assert(settingsTransactionCommit());
  restoredAppearance.unitProfile=WeatherUnitProfile::Metric;
  assert(clockAppearanceSave(restoredAppearance));
  settingsStoreTestReset();
  assert(clockAppearanceLoad(restoredAppearance) && !restoredAppearance.useFahrenheit);
  assert(restoredAppearance.unitProfile==WeatherUnitProfile::Metric);
  assert(restoredAppearance.decimalSeparator == DecimalSeparator::Comma);
  restoredAppearance.decimalSeparator = DecimalSeparator::Automatic;
  assert(clockAppearanceSave(restoredAppearance));
  settingsStoreTestReset();
  assert(clockAppearanceLoad(restoredAppearance));
  assert(restoredAppearance.decimalSeparator == DecimalSeparator::Automatic);
  assert(prefs.begin("clock-look", true) && !prefs.getBytesLength("decimalDot"));
  assert(restoredAppearance.retroDateFormat==10);
  // A normal color-only save must retain the weekday option and survive reboot.
  restoredAppearance.retroForegroundColor=0x123456;
  assert(clockAppearanceSave(restoredAppearance));settingsStoreTestReset();assert(settingsStoreBegin());
  assert(clockAppearanceLoad(restoredAppearance));
  assert(restoredAppearance.retroForegroundColor==0x123456 && restoredAppearance.retroFixedWeekday);
  assert(restoredAppearance.retroDateFormat==10);
  for(uint8_t format=0;format<14;++format) {
    restoredAppearance.retroDateFormat=format;
    assert(clockAppearanceSave(restoredAppearance));settingsStoreTestReset();assert(settingsStoreBegin());
    assert(clockAppearanceLoad(restoredAppearance));assert(restoredAppearance.retroDateFormat==format);
  }
  assert(settingsTransactionBegin());prefs.begin("clock-look");
  assert(prefs.putUChar("retroDateFmt",14)==1);assert(!settingsTransactionCommit());
  settingsTransactionAbort();assert(clockAppearanceLoad(restoredAppearance));assert(restoredAppearance.retroDateFormat==13);
  // Commit the new style to disk (a read within a transaction is insufficient).
  restoredAppearance.style = CLOCK_STYLE_FORECAST;
  assert(clockAppearanceSave(restoredAppearance));
  settingsStoreTestReset();assert(settingsStoreBegin());
  assert(clockAppearanceLoad(restoredAppearance));
  assert(restoredAppearance.style == CLOCK_STYLE_DIGITAL); // legacy forecast selection migrates to a clock
  uint8_t forecastImage[SETTINGS_IMAGE_CAPACITY];size_t forecastSize=0;
  assert(settingsExport(forecastImage,sizeof(forecastImage),forecastSize));
  assert(settingsImport(forecastImage,forecastSize));assert(settingsTransactionCommit());
  assert(settingsTransactionBegin());prefs.begin("clock-look");
  assert(prefs.putUChar("style",4)==1);assert(!settingsTransactionCommit());
  // Older images do not carry the appended key and use its explicit default.
  prefs.begin("clock-look");assert(prefs.remove("retroFixedDay"));assert(prefs.remove("retroDateFmt"));
  assert(clockAppearanceLoad(restoredAppearance));assert(!restoredAppearance.retroFixedWeekday);assert(restoredAppearance.retroDateFormat==0);
  puts("PASS: encrypted full settings restore over clean target, HA/TMEP credentials, web auth, appearance, exact floats and reboot");
}
void testConfigAllocationFailure() {
  fakeNvs::values.clear();
  settingsStoreTestReset();
  assert(settingsStoreBegin());
  const auto before = fakeNvs::values;
  ClockConfig config;
  clockConfigApplyDefaults(config);
  failPsramAllocation = true;
  assert(!clockConfigSave(config));
  assert(!clockConfigLoad(config));
  uint8_t record[sizeof(ClockConfig) + 12] = {};
  assert(!clockConfigDecodeRecord(record, sizeof(record), config));
  assert(fakeNvs::values == before);
  failPsramAllocation = false;
  // The first successful load persists the metric profile with the new config.
  ClockConfig restored;
  assert(clockConfigLoad(restored));
  settingsStoreTestReset();
  ClockAppearanceConfig appearance;
  assert(clockAppearanceLoad(appearance) && appearance.unitProfile==WeatherUnitProfile::Metric);
  assert(appearance.decimalSeparator == DecimalSeparator::Automatic);
  // Repeated saves and loads must use independent scratch buffers.
  for (uint8_t brightness : {21, 82, 37}) {
    config.dayBrightness = brightness;
    assert(clockConfigSave(config));
    assert(clockConfigLoad(restored));
    assert(restored.dayBrightness == brightness);
  }
  puts("PASS: PSRAM exhaustion causes no writes; retry and independent config buffers");
}
void testStyleAutosave() {
  ClockStyleAutosave save;
  assert(!save.due(20000));
  save.select(1, 0, 100);
  assert(!save.due(15099));assert(save.due(15100));
  save.select(2, 0, 15000);
  assert(!save.due(29999));assert(save.due(30000) && save.style()==2);
  save.completed(true,30000);assert(!save.due(60000));
  save.select(1,2,60000);save.select(2,2,61000);
  assert(!save.due(90000)); // Return to saved face: no flash write.
  save.select(0,2,100000);save.cancel();assert(!save.due(120000));
  save.select(1,2,UINT32_MAX-5000);
  assert(!save.due(9998));assert(save.due(9999));
  save.completed(false,10000);
  assert(!save.due(24999));assert(save.due(25000) && save.style()==1);

  settingsStoreTestReset();fakeNvs::values.clear();fakeNvs::fault=fakeNvs::None;
  assert(settingsStoreBegin());
  ClockAppearanceConfig original;
  original.retroForegroundColor=0x123456;
  assert(clockAppearanceSave(original));
  SettingsPreferences receipt;assert(receipt.begin("save-state"));
  assert(receipt.putString("receipt","0123456789abcdef0123456789abcdef")==32);
  uint8_t before[SETTINGS_IMAGE_CAPACITY],after[SETTINGS_IMAGE_CAPACITY];
  size_t beforeSize=0,afterSize=0;
  assert(settingsExport(before,sizeof(before),beforeSize));
  fakeNvs::writes.clear();
  assert(clockAppearanceSaveStyle(CLOCK_STYLE_ANALOG));
  assert(fakeNvs::writes.size()==1);
  assert(fakeNvs::writes[0].first=="clockcfg/settings-v1/style" && fakeNvs::writes[0].second==8);
  settingsStoreTestReset();assert(settingsStoreBegin());
  assert(settingsExport(after,sizeof(after),afterSize));
  assert(beforeSize==afterSize);
  // Stable key ID 1 is the style byte; all other settings and receipt stay intact.
  for(size_t pos=0;pos<beforeSize;) {
    const size_t size=before[pos+1]|(size_t(before[pos+2])<<8);
    if(before[pos]==1) { assert(size==1);assert(after[pos+3]==CLOCK_STYLE_ANALOG); }
    else assert(!memcmp(before+pos,after+pos,size+3));
    pos+=size+3;
  }
  assert(!clockAppearanceSaveStyle(CLOCK_STYLE_FORECAST));
  assert(settingsTransactionBegin());assert(!clockAppearanceSaveStyle(CLOCK_STYLE_DIGITAL));
  assert(settingsTransactionActive());settingsTransactionAbort();
  fakeNvs::fault=fakeNvs::StyleWrite;
  assert(!clockAppearanceSaveStyle(CLOCK_STYLE_RETRO_LCD));
  fakeNvs::fault=fakeNvs::None;
  settingsStoreTestReset();assert(settingsStoreBegin());
  ClockAppearanceConfig restored;assert(clockAppearanceLoad(restored));
  assert(restored.style==CLOCK_STYLE_ANALOG && restored.retroForegroundColor==0x123456);
  fakeNvs::writes.clear();assert(clockAppearanceSaveStyle(CLOCK_STYLE_ANALOG));
  assert(fakeNvs::writes.empty()); // No-op does not touch NVS.
  const auto overrideBaseline=fakeNvs::values;
  for(auto fault:{fakeNvs::SlotWrite,fakeNvs::SlotRead,fakeNvs::SelectorWrite,
                  fakeNvs::PowerAfterSlot,fakeNvs::PowerAfterSelector}) {
    settingsStoreTestReset();fakeNvs::values=overrideBaseline;fakeNvs::fault=fakeNvs::None;
    assert(settingsStoreBegin());assert(settingsImport(before,beforeSize));
    fakeNvs::fault=fault;fakeNvs::slotWritten=false;
    try{assert(!settingsTransactionCommit());}catch(const std::runtime_error&){}
    fakeNvs::fault=fakeNvs::None;settingsStoreTestReset();assert(settingsStoreBegin());
    assert(clockAppearanceLoad(restored));
    assert(restored.style==(fault==fakeNvs::PowerAfterSelector?original.style:CLOCK_STYLE_ANALOG));
  }
  // Restoring identical old bytes repeatedly must never resurrect an override,
  // even after both physical snapshot slots have been reused.
  for(int i=0;i<4;++i) {
    assert(settingsImport(before,beforeSize));assert(settingsTransactionCommit());
    settingsStoreTestReset();assert(settingsStoreBegin());
    assert(clockAppearanceLoad(restored));assert(restored.style==original.style);
  }
  assert(clockAppearanceSaveStyle(CLOCK_STYLE_RETRO_LCD));
  uint8_t exported[SETTINGS_IMAGE_CAPACITY];size_t exportedSize=0;
  assert(settingsExport(exported,sizeof(exported),exportedSize));
  assert(clockAppearanceSaveStyle(CLOCK_STYLE_ANALOG));
  assert(settingsImport(exported,exportedSize));assert(settingsTransactionCommit());
  settingsStoreTestReset();assert(settingsStoreBegin());
  assert(clockAppearanceLoad(restored));assert(restored.style==CLOCK_STYLE_RETRO_LCD);
  fakeNvs::fault=fakeNvs::PowerAfterStyle;
  try{clockAppearanceSaveStyle(CLOCK_STYLE_DIGITAL);assert(false);}catch(const std::runtime_error&){}
  fakeNvs::fault=fakeNvs::None;settingsStoreTestReset();assert(settingsStoreBegin());
  assert(clockAppearanceLoad(restored));assert(restored.style==CLOCK_STYLE_DIGITAL);
  // Migrate an old active-slot selector without a full write on the first swipe.
  Preferences disk;assert(disk.begin("settings-v1",false,"clockcfg"));
  const uint8_t legacySlot=disk.getUInt("commit")&1;
  disk.remove("style");disk.remove("commit");disk.putUChar("active",legacySlot);
  settingsStoreTestReset();assert(settingsStoreBegin());fakeNvs::writes.clear();
  assert(clockAppearanceSaveStyle(CLOCK_STYLE_ANALOG));assert(fakeNvs::writes.size()==1);
  settingsStoreTestReset();assert(settingsStoreBegin());assert(clockAppearanceLoad(restored));
  assert(restored.style==CLOCK_STYLE_ANALOG);
  assert(settingsImport(before,beforeSize));assert(settingsTransactionCommit());
  settingsStoreTestReset();assert(settingsStoreBegin());assert(clockAppearanceLoad(restored));
  assert(restored.style==original.style);
  puts("PASS: single 8-byte NVS write, no-op, legacy migration, snapshot/override power loss, export and restore precedence");
  puts("PASS: style autosave debounce, cancellation, rollover, retry, reboot, preservation of other settings and failed writes");
}

void testImageStream() {
  const char *password = "synthetic-backup-password";
  const char *settings = "authenticated encrypted settings file";
  for (size_t size : {size_t(0), size_t(460800)}) {
    std::vector<uint8_t> plain(size), cipher(size), restored(size);
    for (size_t i = 0; i < size; ++i) plain[i] = (i * 37) & 255;
    BackupStream encrypt; char header[57] = {}; uint8_t tag[16];
    assert(backupStreamStart(encrypt, false, password, settings, header));
    for (size_t offset = 0; offset < size; offset += 4096) {
      size_t count = std::min(size_t(4096), size - offset);
      assert(backupStreamUpdate(encrypt, plain.data() + offset, count, cipher.data() + offset));
    }
    assert(backupStreamFinish(encrypt, tag));
    for (int fault = 0; fault < 6; ++fault) {
      BackupStream decrypt; uint8_t actual[16]; char copy[57]; strcpy(copy, header);
      if (fault == 3) copy[0] = copy[0] == '0' ? '1' : '0';
      assert(backupStreamStart(decrypt, true, fault == 1 ? "wrong-password" : password,
          fault == 2 ? "other encrypted settings" : settings, copy));
      auto input = cipher;
      if (fault == 4 && size) input[size / 2] ^= 1;
      size_t end = fault == 5 && size ? size - 16 : size;
      for (size_t offset = 0; offset < end; offset += 4096) {
        size_t count = std::min(size_t(4096), end - offset);
        assert(backupStreamUpdate(decrypt, input.data() + offset, count, restored.data() + offset));
      }
      assert(backupStreamFinish(decrypt, actual));
      bool valid = memcmp(tag, actual, 16) == 0;
      assert(valid == (fault == 0 || (!size && fault >= 4)));
      if (fault == 0) assert(restored == plain);
    }
  }
  puts("PASS: bounded image GCM, empty/full image, wrong password, settings binding, header/cipher corruption and truncation");
}
int main(){testImageStream();testStyleAutosave();testConfigAllocationFailure();testMigration();testStorage();testCrypto();testCompleteSnapshot();testCorruptStoreRecovery();}
