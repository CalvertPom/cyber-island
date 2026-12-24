#pragma once
#include <WiFi.h>
#include <WebServer.h>

extern WebServer server;

// 网页控制台：手机连上 CyberIsland 热点后打开 http://192.168.4.1
static const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>七月的岛赛博版 CyberIsland</title>
<style>
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  body { margin:0; font-family:-apple-system,"PingFang SC",sans-serif;
         background:#0c1420; color:#e8eef6; text-align:center; }
  h1 { font-size:18px; margin:12px 0 2px; font-weight:500; }
  .sub { font-size:12px; color:#8fa3bd; margin-bottom:10px; min-height:18px; }
  #stage { width:300px; height:260px; margin:0 auto; background:#0d2742;
           border-radius:16px; position:relative; overflow:hidden; }
  svg { width:100%; height:100%; }
  .part { cursor:pointer; }
  .part:active { opacity:.65; }
  .glabel { font-size:12px; color:#8fa3bd; margin:14px 0 6px; }
  .btns { display:flex; flex-wrap:wrap; gap:6px; justify-content:center; padding:0 10px; }
  button { background:#1b2b40; color:#e8eef6; border:1px solid #334a66; border-radius:10px;
           padding:9px 11px; font-size:13px; }
  button:active { background:#24628c; }
  .primary { background:#2a5c7e; border-color:#3f8cb8; }
  .berry { background:#4b2638; border-color:#8c4662; }
  .drum  { background:#4a3820; border-color:#8c6b3c; }
  .wbtn { background:#162436; color:#bfd0e4; border:1px solid #2a3f59; border-radius:16px;
          padding:6px 12px; font-size:12px; min-width:56px; }
  .wbtn.on { background:#24628c; color:#fff; border-color:#3f90c4; }
  .foot { height:22px; }
  #toast { position:fixed; bottom:18px; left:50%; transform:translateX(-50%);
           background:#24628c; padding:8px 16px; border-radius:20px; font-size:13px;
           opacity:0; transition:opacity .2s; white-space:nowrap; }
</style>
</head>
<body>
  <h1>七月的岛赛博版 · 狐狸与猫头鹰</h1>
  <div class="sub" id="status">正在同步现实时间…</div>
  <div id="stage">
    <svg viewBox="0 0 300 260">
      <rect x="0" y="0" width="300" height="142" fill="#174675"/>
      <rect x="0" y="142" width="300" height="118" fill="#125c92"/>
      <ellipse cx="150" cy="196" rx="112" ry="34" fill="#e6c98a"/>
      <ellipse cx="150" cy="188" rx="92" ry="26" fill="#4eaa5c"/>
      <!-- 椰子树 -->
      <path d="M205 198 Q222 162 225 112" fill="none" stroke="#8a5e3a" stroke-width="9" stroke-linecap="round"/>
      <path d="M205 198 Q222 162 225 112" fill="none" stroke="#b08052" stroke-width="3"/>
      <g fill="#3c9450">
        <path d="M225 112 Q195 92 178 108 Q198 106 225 118 Z"/>
        <path d="M225 112 Q208 80 192 80 Q210 92 225 118 Z"/>
        <path d="M225 112 Q230 76 244 76 Q236 94 225 118 Z"/>
        <path d="M225 112 Q256 88 274 104 Q250 104 225 118 Z"/>
        <path d="M225 112 Q262 118 272 138 Q246 124 225 118 Z"/>
        <path d="M225 112 Q188 124 182 144 Q204 126 225 118 Z"/>
      </g>
      <circle cx="219" cy="120" r="5" fill="#764c2a"/>
      <circle cx="230" cy="122" r="5" fill="#764c2a"/>
      <circle cx="225" cy="128" r="4" fill="#8a5a32"/>
      <!-- 挂绳与横木 -->
      <line x1="200" y1="114" x2="200" y2="162" stroke="#e2c892" stroke-width="2"/>
      <line x1="216" y1="114" x2="216" y2="162" stroke="#e2c892" stroke-width="2"/>
      <rect x="194" y="160" width="28" height="5" rx="2" fill="#926436"/>
      <!-- 狐狸 -->
      <g class="part" data-act="feed_fox_meat">
        <ellipse cx="105" cy="182" rx="32" ry="18" fill="#e8702a"/>
        <path d="M78 180 Q62 170 66 158 Q78 160 84 172 Z" fill="#e8702a"/>
        <circle cx="66" cy="158" r="6" fill="#fff8e8"/>
        <ellipse cx="132" cy="168" rx="16" ry="13" fill="#e8702a"/>
        <polygon points="122,158 124,143 132,156" fill="#e8702a"/>
        <polygon points="136,156 144,143 146,158" fill="#e8702a"/>
        <ellipse cx="142" cy="172" rx="8" ry="6" fill="#fff8e8"/>
        <circle cx="138" cy="166" r="2.5" fill="#181414"/>
        <circle cx="148" cy="171" r="2.5" fill="#181414"/>
        <rect x="88" y="196" width="6" height="14" fill="#262024"/>
        <rect x="118" y="196" width="6" height="14" fill="#262024"/>
      </g>
      <!-- 猫头鹰（站在椰子树挂绳横木上） -->
      <g class="part" data-act="feed_owl_meat">
        <ellipse cx="208" cy="140" rx="19" ry="22" fill="#926642"/>
        <ellipse cx="208" cy="148" rx="12" ry="13" fill="#e8d0a2"/>
        <polygon points="192,124 195,111 201,124" fill="#926642"/>
        <polygon points="215,124 221,111 224,124" fill="#926642"/>
        <circle cx="201" cy="134" r="7" fill="#fcf6de"/>
        <circle cx="215" cy="134" r="7" fill="#fcf6de"/>
        <circle cx="202" cy="134" r="4" fill="#f2ba34"/>
        <circle cx="216" cy="134" r="4" fill="#f2ba34"/>
        <circle cx="202" cy="134" r="2" fill="#1c1614"/>
        <circle cx="216" cy="134" r="2" fill="#1c1614"/>
        <polygon points="205,140 211,140 208,147" fill="#f0a42e"/>
      </g>
    </svg>
  </div>
  <div class="glabel">投喂 · 点选食物与对象（点画面里的动物 = 丢肉排）</div>
  <div class="btns">
    <button class="berry" onclick="feed('fox','strawberry')">狐狸·草莓</button>
    <button class="drum"  onclick="feed('fox','drumstick')">狐狸·鸡腿</button>
    <button class="primary" onclick="feed('fox','meat')">狐狸·肉排</button>
    <button class="berry" onclick="feed('owl','strawberry')">猫头鹰·草莓</button>
    <button class="drum"  onclick="feed('owl','drumstick')">猫头鹰·鸡腿</button>
    <button class="primary" onclick="feed('owl','meat')">猫头鹰·肉排</button>
  </div>
  <div class="glabel">请喝咖啡</div>
  <div class="btns">
    <button onclick="act('coffee_fox')">请狐狸喝咖啡</button>
    <button onclick="act('coffee_owl')">请猫头鹰喝咖啡</button>
  </div>
  <div class="glabel">钓鱼状态 · 持续 30 秒</div>
  <div class="btns">
    <button onclick="act('fish_fox')">狐狸钓鱼</button>
    <button onclick="act('fish_owl')">猫头鹰钓鱼</button>
    <button onclick="act('fish_both')">一起钓鱼</button>
  </div>
  <div class="glabel" id="wlabel">天气控制 · 点选即切换</div>
  <div class="btns" id="wbtns"></div>
  <div class="foot"></div>
  <div id="toast"></div>
<script>
  var WNAMES = ['晴','多云','小雨','雷雨','海雾','大风'];
  var FNAME  = {strawberry:'草莓', drumstick:'鸡腿', meat:'肉排'};
  var WHO    = {fox:'狐狸', owl:'猫头鹰'};
  function toast(msg){ var t=document.getElementById('toast'); t.textContent=msg;
    t.style.opacity=1; clearTimeout(t._t); t._t=setTimeout(function(){t.style.opacity=0},1400); }
  function act(a){
    fetch('/a?act='+a).then(function(r){return r.text()}).then(function(msg){
      toast(msg||'ok'); if (a.indexOf('weather')===0) status();
    });
  }
  function feed(who,food){ act('feed&who='+who+'&food='+food); }
  var wbtns = document.getElementById('wbtns');
  WNAMES.forEach(function(name,i){
    var b=document.createElement('button'); b.className='wbtn'; b.textContent=name;
    b.onclick=function(){ act('weather&w='+i); }; wbtns.appendChild(b);
  });
  document.querySelectorAll('.part').forEach(function(el){
    el.addEventListener('click', function(){
      var a = el.dataset.act.split('_');
      feed(a[1], a[2]);
    });
  });
  function syncTime(){ fetch('/t?e='+Math.floor(Date.now()/1000)).catch(function(){}); }
  syncTime(); setInterval(syncTime, 30000);
  function status(){
    fetch('/s').then(function(r){return r.text()}).then(function(t){
      var p=t.split(',');
      if (p.length>=4){
        var h=Number(p[0]), w=Number(p[1]), fox=Math.round(Number(p[2])), owl=Math.round(Number(p[3]));
        var ff=p.length>=6?Number(p[4]):0, of=p.length>=6?Number(p[5]):0;
        var hh=Math.floor(h)%24, mm=Math.floor((h-Math.floor(h))*60)%60;
        var pad=function(n){return n<10?'0'+n:''+n;};
        var phase=(h>=6&&h<17)?'白天':((h>=17&&h<19.5)?'黄昏':'夜晚');
        var fishTxt = (Math.max(ff,of)>0) ? ' · 钓鱼中 '+Math.max(ff,of)+'s' : '';
        document.getElementById('status').textContent =
          pad(hh)+':'+pad(mm)+' '+phase+' · '+WNAMES[w]+' · 狐狸 '+fox+'% / 猫头鹰 '+owl+'%'+fishTxt;
        var kids=wbtns.children;
        for(var i=0;i<kids.length;i++) kids[i].classList.toggle('on', i===w);
      }
    }).catch(function(){});
  }
  status(); setInterval(status, 2000);
</script>
</body>
</html>
)rawliteral";

inline const char* actionToast(const String& act) {
  if (act == "feed_fox_strawberry")   return "丢下草莓，狐狸要跳海草舞啦";
  if (act == "feed_fox_drumstick")    return "丢下鸡腿，狐狸要跳海草舞啦";
  if (act == "feed_fox_meat" || act == "feed_fox")  return "丢下肉排，狐狸要跳海草舞啦";
  if (act == "feed_owl_strawberry")   return "丢下草莓，猫头鹰要眨眼飞一圈";
  if (act == "feed_owl_drumstick")    return "丢下鸡腿，猫头鹰要眨眼飞一圈";
  if (act == "feed_owl_meat" || act == "feed_owl")  return "丢下肉排，猫头鹰要眨眼飞一圈";
  if (act == "feed_both")             return "两个都喂了，看它们表演";
  if (act == "coffee_fox")            return "给狐狸端来一杯热咖啡";
  if (act == "coffee_owl")            return "给猫头鹰端来一杯热咖啡";
  if (act == "coffee_both")           return "两杯咖啡都端上来了";
  if (act == "fish_fox")              return "狐狸坐到岸边，开始钓鱼 30 秒";
  if (act == "fish_owl")              return "猫头鹰挂绳钓鱼 30 秒";
  if (act == "fish_both")             return "两位一起进入钓鱼状态 30 秒";
  if (act == "weather")               return "天气变了";
  if (act == "tap")                   return "互动成功";
  return "ok";
}
