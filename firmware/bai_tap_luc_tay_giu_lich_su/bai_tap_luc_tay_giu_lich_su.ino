#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "HX711.h"

// Cac chan HX711 dang dung trong mach cua ban.
const int HX711_DOUT = 32;
const int HX711_SCK = 33;

// Muc luc hien thi = so dem HX711 thay doi / 1000.
const float SO_DEM_MOI_MUC = 1000.0f;
const int SO_LAN_MOI_BAI = 10;

const char* TEN_WIFI = "LucTay_ESP32";
const char* MAT_KHAU = "luctay2026";

// Dien cau hinh Web app va Realtime Database sau khi tao du an Firebase.
// Day la thong tin cong khai cua ung dung, KHONG dien mat khau tai khoan.
const char* FB_API_KEY = "AIzaSyBc-JkCje_bp2LhzCAe8Sc3DiU3Qy-t0iE";
const char* FB_AUTH_DOMAIN = "ckdt-8b48a.firebaseapp.com";
const char* FB_DATABASE_URL = "https://ckdt-8b48a-default-rtdb.asia-southeast1.firebasedatabase.app";
const char* FB_PROJECT_ID = "ckdt-8b48a";
const char* FB_APP_ID = "1:511533744121:web:4c674582ded162d65b4728";

HX711 can;
WebServer web(80);
Preferences cauHinh;
String tenWifiNha;
String matKhauWifiNha;

bool daLayMoc = false;
long moc = 0;
long thayDoi = 0;
int soMau = 0;
int64_t tongMau = 0;
unsigned long lucCoMau = 0;

enum TrangThaiBaiTap { CHUA_BAT_DAU, NAM_TAY, GIU_MUC, NHA_TAY, HOAN_THANH };
enum CheDoBaiTap { BOP_NHA, GIU_ROI_NHA };
TrangThaiBaiTap trangThai = CHUA_BAT_DAU;
CheDoBaiTap cheDo = BOP_NHA;
float mucMucTieu = 8.0f;
int giuGiay = 3;
unsigned long batDauGiu = 0;
String maBuoi = "";
int soLanXong = 0;
int soLanDat = 0;
int soMauXacNhan = 0;

const char TRANG_WEB[] = R"HTML(
<!doctype html>
<html lang="vi">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Bài tập lực tay</title>
<style>
*{box-sizing:border-box}
body{font-family:Arial,sans-serif;background:#eaf3f8;color:#173047;margin:0;padding:16px}
main{max-width:520px;margin:10px auto;background:white;border-radius:18px;padding:22px;
 box-shadow:0 10px 32px #17304720}
h1{font-size:25px;margin:0 0 8px}h2{font-size:18px;margin:26px 0 10px}
#s{color:#587083;min-height:24px}
#huongDan{font-size:28px;font-weight:bold;text-align:center;padding:20px 8px;margin:16px 0;
 border-radius:14px;background:#e5f2fa;color:#1367a8}
#n{font-size:43px;font-weight:bold;color:#1367a8}
.hang{display:flex;justify-content:space-between;align-items:center;gap:12px;margin:14px 0}
input,select{width:128px;font-size:18px;padding:8px;border:1px solid #a9c2d2;border-radius:9px;background:white}
button{border:0;border-radius:9px;background:#1367a8;color:white;padding:11px 14px;
 font-size:15px;cursor:pointer;margin:5px 3px 0 0}
button.phu{background:#607789}button:disabled,input:disabled,select:disabled{opacity:.5;cursor:not-allowed}
#dem{font-size:24px;font-weight:bold}
.thanh{height:11px;background:#e3edf3;border-radius:8px;overflow:hidden;margin-top:8px}
#tienDo,#giuTienDo{height:100%;width:0;background:#1a9d72;transition:width .15s}
#loi{color:#b3262e;min-height:22px}small,#mucDaChon,#luuY{color:#587083}
#giuHang{display:none}#giuKhung{display:none}
#lichSu h3{font-size:15px;margin:15px 0 5px;color:#265689}
#lichSu p{border-bottom:1px solid #e5edf2;padding:6px 0;margin:0;line-height:1.4}
.cauHinh{border-top:1px solid #dbe6ed;margin-top:22px;padding-top:4px}
.cauHinh input{width:100%;margin:4px 0 8px}
.cauHinh label{display:block;font-size:14px}
#wifiTrangThai,#cloudTrangThai{line-height:1.4;color:#587083}
</style>
</head>
<body>
<main>
<h1>Bài tập lực tay</h1>
<p id="s">Đang kết nối cảm biến...</p>
<div id="huongDan">Chọn chế độ và bấm Bắt đầu</div>
<div class="hang"><span>Mức hiện tại (tương đối)</span><span id="n">--</span></div>
<div class="hang"><label for="cheDo">Chế độ</label>
 <select id="cheDo" onchange="doiCheDo()">
  <option value="bop">Bóp rồi nhả</option>
  <option value="giu">Giữ rồi nhả</option>
 </select></div>
<div class="hang"><label for="muc">Mức cần đạt</label>
 <input id="muc" type="number" min="2" max="100" step="0.5" value="8" inputmode="decimal"></div>
<div class="hang" id="giuHang"><label for="giuGiay">Giữ trong (giây)</label>
 <input id="giuGiay" type="number" min="1" max="30" step="1" value="3" inputmode="numeric"></div>
<div class="hang"><span>Số lần hoàn thành</span><span id="dem">0/10</span></div>
<div class="thanh"><div id="tienDo"></div></div>
<div id="giuKhung"><p id="giuChu">Giữ: 0.0 / 3 giây</p>
 <div class="thanh"><div id="giuTienDo"></div></div></div>
<p id="mucDaChon"></p><p id="loi"></p>
<button id="batDau" onclick="batDau()">Bắt đầu bài tập</button>
<button id="dung" class="phu" onclick="dung()">Dừng</button>
<button id="tare" class="phu" onclick="datLaiMoc()">Đặt lại mốc 0</button>
<p><small>Thả tay trước khi bắt đầu hoặc đặt lại mốc 0. Mức hiển thị chưa phải N hay kg.</small></p>
<h2>Lịch sử tập theo ngày</h2>
<p id="luuY"><small>Lưu trên trình duyệt điện thoại này; xóa dữ liệu trình duyệt sẽ mất lịch sử.</small></p>
<div id="lichSu"></div>
<button class="phu" onclick="xuatCSV()">Xuất CSV</button>
<section class="cauHinh">
 <h2>Kết nối Wi-Fi nhà</h2>
 <p id="wifiTrangThai">Đang kiểm tra kết nối...</p>
 <label for="wifiSsid">Tên Wi-Fi nhà</label><input id="wifiSsid" autocomplete="off">
 <label for="wifiPass">Mật khẩu Wi-Fi nhà</label><input id="wifiPass" type="password" autocomplete="new-password">
 <button onclick="luuWifi()">Kết nối</button>
 <p><small>Sau khi kết nối, cho điện thoại vào cùng Wi-Fi nhà và mở địa chỉ IP hiện ở trên.</small></p>
</section>
<section class="cauHinh">
 <h2>Đồng bộ cho người nhà</h2>
 <p id="cloudTrangThai">Đang kiểm tra cấu hình...</p>
 <div id="dangNhapCloud">
  <label for="cloudEmail">Email tài khoản gia đình</label><input id="cloudEmail" type="email" autocomplete="username">
  <label for="cloudPass">Mật khẩu ứng dụng</label><input id="cloudPass" type="password" autocomplete="current-password">
  <button onclick="dangNhap()">Đăng nhập</button>
 </div>
 <button class="phu" onclick="dongBoLichSu()">Đồng bộ ngay</button>
 <button class="phu" onclick="dangXuat()">Đăng xuất</button>
 <p><small>Lịch sử vẫn lưu trên điện thoại; chỉ các buổi đã đồng bộ mới hiện từ xa.</small></p>
</section>
</main>
<script>
const KHOA='lucTayLichSuV1';
let audioCtx=null,lanDatTruoc=null,dangCapNhat=false,duLieuCu=null;
let cloud=null,nguoiDungCloud=null,dangDongBo=false,dangKhoiTaoCloud=false;
function $(id){return document.getElementById(id)}
function doiCheDo(){$('giuHang').style.display=$('cheDo').value==='giu'?'flex':'none'}
function docLichSu(){
 try{let a=JSON.parse(localStorage.getItem(KHOA)||'[]');return Array.isArray(a)?a:[]}
 catch(e){$('luuY').textContent='Không đọc được lịch sử trên trình duyệt này.';return []}
}
function luuLichSu(a){
 try{localStorage.setItem(KHOA,JSON.stringify(a.slice(-200)))}
 catch(e){$('luuY').textContent='Không lưu được lịch sử. Hãy kiểm tra dung lượng hoặc chế độ riêng tư.'}
}
function ngayBatDau(id){
 let z=new Date(Number(id));
 if(!Number.isFinite(z.getTime()))z=new Date();
 let pad=n=>String(n).padStart(2,'0');
 return {ngay:z.getFullYear()+'-'+pad(z.getMonth()+1)+'-'+pad(z.getDate()),
         gio:pad(z.getHours())+':'+pad(z.getMinutes())};
}
function ghiNhanBuoi(d,trangThaiRieng){
 if(!d||!/^\d{12,16}$/.test(d.maBuoi||''))return;
 let a=docLichSu(),x=a.find(v=>v.id===d.maBuoi),thoiDiem=ngayBatDau(d.maBuoi);
 let tinhTrang=trangThaiRieng||(d.trangThai===4?'Hoàn thành':'Chưa hoàn tất');
 if(!x){x={id:d.maBuoi,ngay:thoiDiem.ngay,gio:thoiDiem.gio};a.push(x)}
 if(x.soLan===d.soLanXong&&x.tinhTrang===tinhTrang)return;
 x.cheDo=d.cheDo===1?'Giữ rồi nhả':'Bóp rồi nhả';
 x.muc=Number(d.mucMucTieu).toFixed(1);
 x.giuGiay=d.cheDo===1?Number(d.giuGiay):0;
 x.soLan=d.soLanXong;
 x.tinhTrang=tinhTrang;
 x.phienBan=(x.phienBan||0)+1;
 x.daDongBo=false;
 luuLichSu(a);veLichSu();dongBoLichSu();
}
function veLichSu(){
 let a=docLichSu().sort((x,y)=>y.id.localeCompare(x.id)),box=$('lichSu');
 box.replaceChildren();
 if(!a.length){let p=document.createElement('p');p.textContent='Chưa có buổi tập nào.';box.appendChild(p);return}
 let ngayCu='';
 for(let x of a){
  if(x.ngay!==ngayCu){
   ngayCu=x.ngay;
   let h=document.createElement('h3');
   let trongNgay=a.filter(v=>v.ngay===ngayCu);
   h.textContent=ngayCu+' · '+trongNgay.length+' buổi · '+trongNgay.reduce((s,v)=>s+Number(v.soLan||0),0)+' lần';
   box.appendChild(h);
  }
  let p=document.createElement('p');
  p.textContent=x.gio+' — '+x.cheDo+' · mức '+x.muc+
   (x.giuGiay?' · giữ '+x.giuGiay+' giây':'')+
   ' · '+x.soLan+'/10 · '+x.tinhTrang+
   (x.daDongBo?' · Đã đồng bộ':' · Chưa đồng bộ');
  box.appendChild(p);
 }
}
function xuatCSV(){
 let a=docLichSu();
 if(!a.length)return;
 let rows=[['Ngày','Giờ','Chế độ','Mức','Giữ (giây)','Số lần','Trạng thái']];
 for(let x of a)rows.push([x.ngay,x.gio,x.cheDo,x.muc,x.giuGiay,x.soLan,x.tinhTrang]);
 let csv='\ufeff'+rows.map(row=>row.map(v=>'"'+String(v??'').replaceAll('"','""')+'"').join(',')).join('\r\n');
 let url=URL.createObjectURL(new Blob([csv],{type:'text/csv;charset=utf-8'}));
 let link=document.createElement('a');link.href=url;link.download='lich_su_luc_tay.csv';
 document.body.appendChild(link);link.click();link.remove();setTimeout(()=>URL.revokeObjectURL(url),1000);
}
async function batAmThanh(){
 try{let Audio=window.AudioContext||window.webkitAudioContext;
  if(!Audio)return;audioCtx=audioCtx||new Audio();await audioCtx.resume()}catch(e){}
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
  let s=$('s'),n=$('n');
  if(!d.coTinHieu){s.textContent='Không có tín hiệu HX711';n.textContent='--'}
  else if(!d.daLayMoc){s.textContent='Đang lấy mốc: thả tay, đừng bóp';n.textContent='--'}
  else{s.textContent='Cảm biến đã sẵn sàng';n.textContent=Number(d.mucLuc).toFixed(1)}
  let huong=$('huongDan');
  if(d.trangThai===1){huong.textContent='✊ BÓP ĐẾN MỨC ĐÃ CHỌN';huong.style.background='#e5f2fa'}
  else if(d.trangThai===2){huong.textContent='✊ GIỮ LỰC';huong.style.background='#fff2d8'}
  else if(d.trangThai===3){huong.textContent='🖐️ NHẢ TAY';huong.style.background='#e2f6eb'}
  else if(d.trangThai===4){huong.textContent='✅ HOÀN THÀNH';huong.style.background='#e2f6eb'}
  else{huong.textContent='Chọn chế độ và bấm Bắt đầu';huong.style.background='#e5f2fa'}
  $('dem').textContent=d.soLanXong+'/10';
  $('tienDo').style.width=(d.soLanXong*10)+'%';
  let dangTap=d.trangThai>=1&&d.trangThai<=3;
  if(dangTap){
   $('cheDo').value=d.cheDo===1?'giu':'bop';
   $('muc').value=d.mucMucTieu;
   $('giuGiay').value=d.giuGiay;
   doiCheDo();
  }
  $('batDau').disabled=dangTap||!d.coTinHieu||!d.daLayMoc;
  $('dung').disabled=!dangTap;
  $('tare').disabled=dangTap;
  $('muc').disabled=dangTap;
  $('cheDo').disabled=dangTap;
  $('giuGiay').disabled=dangTap;
  $('giuKhung').style.display=d.cheDo===1&&dangTap?'block':'none';
  let giuDa=Math.min(Number(d.giuDaMs)/1000,Number(d.giuGiay));
  $('giuChu').textContent='Giữ: '+giuDa.toFixed(1)+' / '+d.giuGiay+' giây';
  $('giuTienDo').style.width=(d.giuGiay?Math.min(100,giuDa/d.giuGiay*100):0)+'%';
  $('mucDaChon').textContent=d.trangThai===3?
   'Nhả về mức '+(d.mucMucTieu-1).toFixed(1)+' hoặc thấp hơn để tính một lần':
   (dangTap?'Mức đã chọn: '+Number(d.mucMucTieu).toFixed(1):'');
  if(lanDatTruoc!==null&&d.soLanDat>lanDatTruoc)bip();
  lanDatTruoc=d.soLanDat;
  if(d.maBuoi)ghiNhanBuoi(d);
  duLieuCu=d;
 }catch(e){$('s').textContent='Mất kết nối với ESP32'}
 finally{dangCapNhat=false}
}
async function batDau(){
 await batAmThanh();
 try{
  let muc=$('muc').value,cheDo=$('cheDo').value,giuGiay=$('giuGiay').value;
  let id=String(Date.now());
  let body=new URLSearchParams({muc,cheDo,giuGiay,id});
  let r=await fetch('/start',{method:'POST',body});
  $('loi').textContent=r.ok?'':await r.text();
  if(r.ok){lanDatTruoc=0;await capNhat()}
 }catch(e){$('loi').textContent='Không kết nối được ESP32'}
}
async function dung(){
 try{
  let r=await fetch('/stop',{method:'POST'});
  if(r.ok&&duLieuCu)ghiNhanBuoi(duLieuCu,'Dừng');
  await capNhat();
 }catch(e){$('loi').textContent='Không kết nối được ESP32'}
}
async function datLaiMoc(){
 try{await fetch('/tare',{method:'POST'});await capNhat()}
 catch(e){$('loi').textContent='Không kết nối được ESP32'}
}
async function kiemTraWifi(){
 try{
  let d=await(await fetch('/wifi-status',{cache:'no-store'})).json();
  $('wifiTrangThai').textContent=d.connected?
   'ESP32 đã vào Wi-Fi nhà. Địa chỉ trang tập: http://'+d.ip:
   'ESP32 chưa vào Wi-Fi nhà. Trang tập vẫn dùng được qua LucTay_ESP32.';
 }catch(e){$('wifiTrangThai').textContent='Không đọc được trạng thái Wi-Fi.'}
}
async function luuWifi(){
 try{
  let ssid=$('wifiSsid').value.trim(),pass=$('wifiPass').value;
  let r=await fetch('/wifi',{method:'POST',body:new URLSearchParams({ssid,pass})});
  $('wifiTrangThai').textContent=await r.text();
  $('wifiPass').value='';
  setTimeout(kiemTraWifi,4000);
 }catch(e){$('wifiTrangThai').textContent='Không gửi được cấu hình Wi-Fi.'}
}
async function khoiTaoCloud(){
 if(cloud||dangKhoiTaoCloud)return;
 dangKhoiTaoCloud=true;
 try{
  let cfg=await(await fetch('/firebase-config',{cache:'no-store'})).json();
  if(!cfg.apiKey||!cfg.databaseURL||!cfg.projectId||!cfg.appId){
   $('cloudTrangThai').textContent='Chưa điền cấu hình Firebase trong code ESP32.';
   return;
  }
  const g='https://www.gstatic.com/firebasejs/13.4.0/';
  const [appM,authM,dbM]=await Promise.all([
   import(g+'firebase-app.js'),import(g+'firebase-auth.js'),import(g+'firebase-database.js')
  ]);
  const app=appM.initializeApp(cfg);
  cloud={authM,dbM,auth:authM.getAuth(app),db:dbM.getDatabase(app)};
  authM.onAuthStateChanged(cloud.auth,u=>{
   nguoiDungCloud=u;
   $('dangNhapCloud').style.display=u?'none':'block';
   $('cloudTrangThai').textContent=u?
    'Đã đăng nhập: '+u.email+'. Đang đồng bộ lịch sử...':
    'Chưa đăng nhập tài khoản gia đình.';
   if(u)dongBoLichSu();
  });
 }catch(e){
  $('cloudTrangThai').textContent='Chưa kết nối được Firebase. Kiểm tra Internet và cấu hình.';
 }finally{dangKhoiTaoCloud=false}
}
async function dangNhap(){
 if(!cloud){$('cloudTrangThai').textContent='Firebase chưa sẵn sàng.';return}
 try{
  await cloud.authM.signInWithEmailAndPassword(
   cloud.auth,$('cloudEmail').value.trim(),$('cloudPass').value);
  $('cloudPass').value='';
 }catch(e){$('cloudTrangThai').textContent='Đăng nhập thất bại. Kiểm tra email và mật khẩu ứng dụng.'}
}
async function dangXuat(){
 if(cloud)await cloud.authM.signOut(cloud.auth);
}
async function dongBoLichSu(){
 if(!cloud||!nguoiDungCloud||dangDongBo)return;
 dangDongBo=true;
 try{
  let a=docLichSu();
  for(let x of a.filter(v=>!v.daDongBo)){
   const phienBan=x.phienBan||0;
   const banGhi={
    startedAt:Number(x.id),ngay:x.ngay,gio:x.gio,
    cheDo:x.cheDo,muc:Number(x.muc),giuGiay:Number(x.giuGiay||0),
    soLan:Number(x.soLan||0),tinhTrang:x.tinhTrang
   };
   await cloud.dbM.set(
    cloud.dbM.ref(cloud.db,'users/'+nguoiDungCloud.uid+'/sessions/'+x.id),banGhi);
   let moi=docLichSu(),y=moi.find(v=>v.id===x.id);
   if(y&&(y.phienBan||0)===phienBan){
    y.daDongBo=true;luuLichSu(moi);veLichSu();
   }
  }
  $('cloudTrangThai').textContent='Đã đồng bộ. Người nhà có thể xem các buổi đã gửi.';
 }catch(e){
  $('cloudTrangThai').textContent='Chưa đồng bộ được. Lịch sử vẫn ở điện thoại; sẽ thử lại khi có mạng.';
 }finally{dangDongBo=false}
}
doiCheDo();veLichSu();setInterval(capNhat,150);capNhat();
kiemTraWifi();setInterval(kiemTraWifi,10000);
khoiTaoCloud();setInterval(()=>{if(!cloud)khoiTaoCloud();else dongBoLichSu()},10000);
</script>
</body>
</html>
)HTML";

bool coTinHieu() {
  return lucCoMau != 0 && (millis() - lucCoMau < 1500);
}

void datLaiBaiTap() {
  trangThai = CHUA_BAT_DAU;
  batDauGiu = 0;
  maBuoi = "";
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
        if (cheDo == GIU_ROI_NHA) {
          trangThai = GIU_MUC;
          batDauGiu = millis();
        } else {
          trangThai = NHA_TAY;
          soLanDat++;
        }
        soMauXacNhan = 0;
      }
    } else {
      soMauXacNhan = 0;
    }
  } else if (trangThai == GIU_MUC) {
    // Giu lien tuc: neu muc giam duoi T, dong ho giu quay ve 0.
    if (thayDoi < nguongDat) {
      trangThai = NAM_TAY;
      batDauGiu = 0;
      soMauXacNhan = 0;
    } else if (millis() - batDauGiu >= (unsigned long)giuGiay * 1000UL) {
      trangThai = NHA_TAY;
      soLanDat++;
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
  json += ",\"cheDo\":";
  json += String((int)cheDo);
  json += ",\"giuGiay\":";
  json += String(giuGiay);
  json += ",\"giuDaMs\":";
  json += String(trangThai == GIU_MUC ? millis() - batDauGiu : 0);
  json += ",\"maBuoi\":\"";
  json += maBuoi;
  json += "\"";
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
  if (trangThai == NAM_TAY || trangThai == GIU_MUC || trangThai == NHA_TAY) {
    web.send(409, "text/plain; charset=utf-8", "Bài tập đang chạy.");
    return;
  }
  float muc = web.arg("muc").toFloat();
  if (!(muc >= 2.0f && muc <= 100.0f)) {
    web.send(400, "text/plain; charset=utf-8", "Chọn mức từ 2 đến 100.");
    return;
  }
  String chonCheDo = web.arg("cheDo");
  if (chonCheDo != "bop" && chonCheDo != "giu") {
    web.send(400, "text/plain; charset=utf-8", "Chế độ không hợp lệ.");
    return;
  }
  int soGiay = web.arg("giuGiay").toInt();
  if (chonCheDo == "giu" && (soGiay < 1 || soGiay > 30)) {
    web.send(400, "text/plain; charset=utf-8", "Chọn thời gian giữ từ 1 đến 30 giây.");
    return;
  }
  String id = web.arg("id");
  if (id.length() < 12 || id.length() > 16) {
    web.send(400, "text/plain; charset=utf-8", "Mã buổi tập không hợp lệ.");
    return;
  }
  for (unsigned int i = 0; i < id.length(); i++) {
    if (id[i] < '0' || id[i] > '9') {
      web.send(400, "text/plain; charset=utf-8", "Mã buổi tập không hợp lệ.");
      return;
    }
  }
  long nguongNha = (long)(muc * SO_DEM_MOI_MUC + 0.5f) - (long)SO_DEM_MOI_MUC;
  if (thayDoi > nguongNha) {
    web.send(409, "text/plain; charset=utf-8", "Thả tay hoàn toàn rồi bấm Bắt đầu.");
    return;
  }
  datLaiBaiTap();
  mucMucTieu = muc;
  cheDo = chonCheDo == "giu" ? GIU_ROI_NHA : BOP_NHA;
  giuGiay = chonCheDo == "giu" ? soGiay : 0;
  maBuoi = id;
  trangThai = NAM_TAY;
  web.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);
  can.begin(HX711_DOUT, HX711_SCK);
  batDauLayMoc();

  cauHinh.begin("luctaywifi", false);
  tenWifiNha = cauHinh.getString("ssid", "");
  matKhauWifiNha = cauHinh.getString("pass", "");
  WiFi.mode(WIFI_AP_STA);
  if (!WiFi.softAP(TEN_WIFI, MAT_KHAU)) {
    Serial.println("Khong tao duoc Wi-Fi. Nhan RESET de thu lai.");
  }
  if (tenWifiNha.length()) {
    WiFi.begin(tenWifiNha.c_str(), matKhauWifiNha.c_str());
  }
  web.on("/", HTTP_GET, []() {
    web.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    web.send(200, "text/html; charset=utf-8", TRANG_WEB);
  });
  web.on("/data", HTTP_GET, guiDuLieu);
  web.on("/wifi-status", HTTP_GET, []() {
    bool daKetNoi = WiFi.status() == WL_CONNECTED;
    String json = "{\"connected\":";
    json += daKetNoi ? "true" : "false";
    json += ",\"ip\":\"";
    if (daKetNoi) json += WiFi.localIP().toString();
    json += "\"}";
    web.send(200, "application/json", json);
  });
  web.on("/wifi", HTTP_POST, []() {
    String ssid = web.arg("ssid");
    String pass = web.arg("pass");
    if (ssid.length() < 1 || ssid.length() > 32 ||
        (pass.length() != 0 && (pass.length() < 8 || pass.length() > 63))) {
      web.send(400, "text/plain; charset=utf-8", "Tên hoặc mật khẩu Wi-Fi không hợp lệ.");
      return;
    }
    tenWifiNha = ssid;
    matKhauWifiNha = pass;
    cauHinh.putString("ssid", tenWifiNha);
    cauHinh.putString("pass", matKhauWifiNha);
    WiFi.disconnect();
    WiFi.begin(tenWifiNha.c_str(), matKhauWifiNha.c_str());
    web.send(200, "text/plain; charset=utf-8", "Đang kết nối Wi-Fi nhà...");
  });
  web.on("/firebase-config", HTTP_GET, []() {
    String json = "{\"apiKey\":\"";
    json += FB_API_KEY;
    json += "\",\"authDomain\":\"";
    json += FB_AUTH_DOMAIN;
    json += "\",\"databaseURL\":\"";
    json += FB_DATABASE_URL;
    json += "\",\"projectId\":\"";
    json += FB_PROJECT_ID;
    json += "\",\"appId\":\"";
    json += FB_APP_ID;
    json += "\"}";
    web.send(200, "application/json", json);
  });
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
    } else if (daLayMoc && soMau >= 1) {
      long giaTriTho = (long)(tongMau / soMau);
      tongMau = 0;
      soMau = 0;
      thayDoi = labs(giaTriTho - moc);
      capNhatBaiTap();
      // Arduino Serial Plotter: one line per HX711 reading.
      Serial.print("Raw:"); Serial.print(giaTriTho); Serial.print(",Baseline:");
      Serial.println(moc);
    }
  } else if (trangThai == NAM_TAY || trangThai == GIU_MUC || trangThai == NHA_TAY) {
    if (!coTinHieu()) datLaiBaiTap();
  }
  delay(1);
}

