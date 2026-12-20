#include "setup_access_point.h"
#include <WiFi.h>
#include <WebServer.h>
#include "HX711.h"

// Cac chan HX711 dang dung trong mach cua ban.
const int HX711_DOUT = 32;
const int HX711_SCK = 33;

// Muc luc hien thi = so dem HX711 thay doi / 1000.
const float SO_DEM_MOI_MUC = 1000.0f;
const int SO_LAN_MOI_BAI = 10;

const char* TEN_WIFI = "LucTay_ESP32";

HX711 can;
WebServer web(80);

bool daLayMoc = false;
long moc = 0;
long thayDoi = 0;
int soMau = 0;
int64_t tongMau = 0;
unsigned long lucCoMau = 0;

enum TrangThaiBaiTap { CHUA_BAT_DAU, NAM_TAY, NHA_TAY, HOAN_THANH };
TrangThaiBaiTap trangThai = CHUA_BAT_DAU;
float mucMucTieu = 8.0f;
int soLanXong = 0;
int soLanDat = 0;
int soMauXacNhan = 0;

const char TRANG_WEB[] = R"HTML(
<!doctype html><html lang="vi"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Bài tập lực tay</title>
<style>
*{box-sizing:border-box}body{font-family:Arial,sans-serif;background:#eaf3f8;color:#173047;
margin:0;padding:20px}main{max-width:460px;margin:20px auto;background:white;border-radius:20px;
padding:24px;box-shadow:0 10px 32px #17304720}h1{font-size:26px;margin:0 0 8px}
#s{color:#587083;min-height:24px}#huongDan{font-size:31px;font-weight:bold;text-align:center;
padding:24px 8px;margin:18px 0;border-radius:16px;background:#e5f2fa;color:#1367a8}
#n{font-size:48px;font-weight:bold;color:#1367a8}
.hang{display:flex;justify-content:space-between;align-items:center;gap:12px;margin:16px 0}
input{width:100px;font-size:20px;padding:9px;border:1px solid #a9c2d2;border-radius:9px}
button{border:0;border-radius:9px;background:#1367a8;color:white;padding:12px 16px;
font-size:16px;cursor:pointer;margin:5px 3px 0 0}button.phu{background:#607789}
button:disabled,input:disabled{opacity:.5;cursor:not-allowed}#dem{font-size:25px;font-weight:bold}
.thanh{height:12px;background:#e3edf3;border-radius:8px;overflow:hidden;margin-top:8px}
#tienDo{height:100%;width:0;background:#1a9d72;transition:width .25s}
#loi{color:#b3262e;min-height:22px}small,#mucDaChon{color:#587083}
</style>
<main><h1>Bài tập lực tay</h1>
<p id="s">Đang kết nối cảm biến...</p>
<div id="huongDan">Chọn mức và bấm Bắt đầu</div>
<div class="hang"><span>Mức lực hiện tại</span><span id="n">--</span></div>
<div class="hang"><label for="muc">Mức cần đạt</label>
<input id="muc" type="number" min="2" max="100" step="0.5" value="8" inputmode="decimal"></div>
<div class="hang"><span>Số lần hoàn thành</span><span id="dem">0/10</span></div>
<div class="thanh"><div id="tienDo"></div></div>
<p id="mucDaChon"></p><p id="loi"></p>
<button id="batDau" onclick="batDau()">Bắt đầu bài tập</button>
<button id="dung" class="phu" onclick="dung()">Dừng</button>
<button id="tare" class="phu" onclick="datLaiMoc()">Đặt lại mốc 0</button>
<p><small>Thả tay trước khi bắt đầu hoặc đặt lại mốc 0.</small></p>
</main>
<script>
let audioCtx=null,lanDatTruoc=null,dangCapNhat=false;
async function batAmThanh(){
 try{let Audio=window.AudioContext||window.webkitAudioContext;
  if(!Audio)return;
  audioCtx=audioCtx||new Audio();await audioCtx.resume();
 }catch(e){}
}
function bip(){
 if(!audioCtx||audioCtx.state!=='running')return;
 let t=audioCtx.currentTime,o=audioCtx.createOscillator(),g=audioCtx.createGain();
 o.type='sine';o.frequency.value=880;
 g.gain.setValueAtTime(0.001,t);
 g.gain.exponentialRampToValueAtTime(0.2,t+0.02);
 g.gain.exponentialRampToValueAtTime(0.001,t+0.23);
 o.connect(g);g.connect(audioCtx.destination);o.start(t);o.stop(t+0.24);
}
async function capNhat(){
 if(dangCapNhat)return;dangCapNhat=true;
 try{
  let d=await(await fetch('/data',{cache:'no-store'})).json();
  let s=document.getElementById('s'),n=document.getElementById('n');
  if(!d.coTinHieu){s.textContent='Không có tín hiệu HX711';n.textContent='--';}
  else if(!d.daLayMoc){s.textContent='Đang lấy mốc: thả tay, đừng bóp';n.textContent='--';}
  else{s.textContent='Cảm biến đã sẵn sàng';n.textContent=d.mucLuc.toFixed(1);}

  let huong=document.getElementById('huongDan');
  if(d.trangThai===1){huong.textContent='✊ NẮM TAY';huong.style.background='#e5f2fa';}
  else if(d.trangThai===2){huong.textContent='🖐️ NHẢ TAY';huong.style.background='#e2f6eb';}
  else if(d.trangThai===3){huong.textContent='✅ HOÀN THÀNH';huong.style.background='#e2f6eb';}
  else{huong.textContent='Chọn mức và bấm Bắt đầu';huong.style.background='#e5f2fa';}

  document.getElementById('dem').textContent=d.soLanXong+'/10';
  document.getElementById('tienDo').style.width=(d.soLanXong*10)+'%';
  let dangTap=d.trangThai===1||d.trangThai===2;
  document.getElementById('batDau').disabled=dangTap||!d.coTinHieu||!d.daLayMoc;
  document.getElementById('dung').disabled=!dangTap;
  document.getElementById('tare').disabled=dangTap;
  document.getElementById('muc').disabled=dangTap;
  document.getElementById('mucDaChon').textContent=d.trangThai===2?
   'Nhả về '+(d.mucMucTieu-1).toFixed(1)+' hoặc thấp hơn để tính một lần':
   (dangTap?'Mức đã chọn: '+d.mucMucTieu.toFixed(1):'');

  if(lanDatTruoc!==null&&d.soLanDat>lanDatTruoc)bip();
  lanDatTruoc=d.soLanDat;
 }catch(e){document.getElementById('s').textContent='Mất kết nối với ESP32';}
 finally{dangCapNhat=false;}
}
async function batDau(){
 await batAmThanh();
 try{
  let muc=document.getElementById('muc').value;
  let r=await fetch('/start',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
   body:'muc='+encodeURIComponent(muc)});
  if(r.ok)lanDatTruoc=0;
  document.getElementById('loi').textContent=r.ok?'':await r.text();capNhat();
 }catch(e){document.getElementById('loi').textContent='Không kết nối được ESP32';}
}
async function dung(){await fetch('/stop',{method:'POST'});capNhat();}
async function datLaiMoc(){await fetch('/tare',{method:'POST'});capNhat();}
setInterval(capNhat,150);capNhat();
</script></html>
)HTML";

bool coTinHieu() {
  return lucCoMau != 0 && (millis() - lucCoMau < 1500);
}

void datLaiBaiTap() {
  trangThai = CHUA_BAT_DAU;
  soLanXong = 0;
  soLanDat = 0;
  soMauXacNhan = 0;
}

void batDauLayMoc() {
  datLaiBaiTap();
  daLayMoc = false;
  soMau = 0;
  tongMau = 0;
  thayDoi = 0;
}

void capNhatBaiTap() {
  long nguongDat = (long)(mucMucTieu * SO_DEM_MOI_MUC + 0.5f);
  long nguongNha = nguongDat - (long)SO_DEM_MOI_MUC;

  if (trangThai == NAM_TAY) {
    if (thayDoi >= nguongDat) {
      if (++soMauXacNhan >= 2) {
        trangThai = NHA_TAY;
        soLanDat++;
        soMauXacNhan = 0;
      }
    } else {
      soMauXacNhan = 0;
    }
  } else if (trangThai == NHA_TAY) {
    if (thayDoi <= nguongNha) {
      if (++soMauXacNhan >= 2) {
        soLanXong++;
        trangThai = (soLanXong >= SO_LAN_MOI_BAI) ? HOAN_THANH : NAM_TAY;
        soMauXacNhan = 0;
      }
    } else {
      soMauXacNhan = 0;
    }
  }
}

void guiDuLieu() {
  String json = "{\"coTinHieu\":";
  json += coTinHieu() ? "true" : "false";
  json += ",\"daLayMoc\":";
  json += daLayMoc ? "true" : "false";
  json += ",\"mucLuc\":";
  json += String(thayDoi / SO_DEM_MOI_MUC, 2);
  json += ",\"mucMucTieu\":";
  json += String(mucMucTieu, 1);
  json += ",\"trangThai\":";
  json += String((int)trangThai);
  json += ",\"soLanXong\":";
  json += String(soLanXong);
  json += ",\"soLanDat\":";
  json += String(soLanDat);
  json += "}";
  web.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  web.send(200, "application/json", json);
}

void batDauBaiTap() {
  if (!coTinHieu() || !daLayMoc) {
    web.send(409, "text/plain; charset=utf-8", "Chờ cảm biến lấy mốc 0 trước.");
    return;
  }
  if (trangThai == NAM_TAY || trangThai == NHA_TAY) {
    web.send(409, "text/plain; charset=utf-8", "Bài tập đang chạy.");
    return;
  }
  float muc = web.arg("muc").toFloat();
  if (!(muc >= 2.0f && muc <= 100.0f)) {
    web.send(400, "text/plain; charset=utf-8", "Chọn mức từ 2 đến 100.");
    return;
  }
  long nguongNha = (long)(muc * SO_DEM_MOI_MUC + 0.5f) - (long)SO_DEM_MOI_MUC;
  if (thayDoi > nguongNha) {
    web.send(409, "text/plain; charset=utf-8", "Thả tay hoàn toàn rồi bấm Bắt đầu.");
    return;
  }
  datLaiBaiTap();
  mucMucTieu = muc;
  trangThai = NAM_TAY;
  web.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);
  Serial.println("BAI TAP LUC TAY - 10 LAN");
  can.begin(HX711_DOUT, HX711_SCK);
  batDauLayMoc();

  WiFi.mode(WIFI_AP);
  if (!startSetupAccessPoint(TEN_WIFI)) {
    Serial.println("Khong tao duoc Wi-Fi. Nhan RESET de thu lai.");
  }
  Serial.print("Mo trang: http://");
  Serial.println(WiFi.softAPIP());

  web.on("/", HTTP_GET, []() {
    web.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    web.send(200, "text/html; charset=utf-8", TRANG_WEB);
  });
  web.on("/data", HTTP_GET, guiDuLieu);
  web.on("/start", HTTP_POST, batDauBaiTap);
  web.on("/stop", HTTP_POST, []() {
    datLaiBaiTap();
    web.send(200, "text/plain", "OK");
  });
  web.on("/tare", HTTP_POST, []() {
    batDauLayMoc();
    web.send(200, "text/plain", "OK");
  });
  web.begin();
}

void loop() {
  handleSetupAccessPointSerial();
  web.handleClient();

  if (can.is_ready()) {
    long mau = can.read();
    lucCoMau = millis();
    tongMau += mau;
    soMau++;

    if (!daLayMoc && soMau >= 20) {
      moc = (long)(tongMau / soMau);
      tongMau = 0;
      soMau = 0;
      daLayMoc = true;
      Serial.print("Moc 0: ");
      Serial.println(moc);
    } else if (daLayMoc && soMau >= 1) {
      long giaTriTho = (long)(tongMau / soMau);
      tongMau = 0;
      soMau = 0;
      thayDoi = labs(giaTriTho - moc);
      capNhatBaiTap();
      Serial.print("Muc luc: ");
      Serial.println(thayDoi / SO_DEM_MOI_MUC, 1);
    }
  } else if (trangThai == NAM_TAY || trangThai == NHA_TAY) {
    if (!coTinHieu()) datLaiBaiTap();
  }
  delay(1);
}
