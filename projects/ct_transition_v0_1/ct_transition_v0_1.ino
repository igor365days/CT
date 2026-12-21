// ============================================================
// COMMON v0.42 WIFI - TECHNICAL STABILIZATION
// Wi-Fi-only technical stabilization baseline derived from optimized COMMON v0.41 WIFI.
// Bluetooth Classic implementation and lifecycle calls are excluded.
// Wi-Fi, web server, configuration, recovery and OTA logic are preserved.
// ============================================================

// ============================================================
// CT — ESP32 CONTROLLER PLATFORM
// COMMON v0.42 WIFI - TECHNICAL STABILIZATION
//
// Supported targets: ESP32-C3 and Classic ESP32
// Arduino IDE 2.3.10 / Espressif Arduino core 3.3.12
//
// CT platform services:
// - Controller identity and configuration
// - Wi-Fi, DHCP / Static IP, setup and recovery AP
// - Persistent storage
// - HTTP server and authentication
// - UART / TCP transport services
// - OTA, diagnostics and system maintenance
//
// This firmware composition does not select a concrete APPLICATION.
// ============================================================


// ============================================================
// COMMON — LIBRARIES
// ============================================================

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Update.h>
#include <esp_system.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

// COMMON-owned generic logical UART service and target pin mapping.
#include "ct_build_info.h"
#include "ct_uart_service.h"
#include "ct_tcp_service.h"
#include "ct_app_storage.h"
#include "ct_app_file_storage.h"
#include "ct_app_web_action_contract.h"
#include "ct_app_file_upload_contract.h"
#include "ct_app_web_routes.h"
#include "ct_localization.h"
#include "ct_localization_generated.h"
// Large, immutable UI translation engine is stored in flash and streamed to clients.
// Shared interface stylesheet stored in flash.
static const char COMMON_UI_CSS[] PROGMEM = R"COMMONCSS(body{font-family:Arial,sans-serif;background:#f2f2f2;margin:0;padding:0 12px 12px;}.container{max-width:700px;margin:0 auto;background:white;padding:14px;border-radius:8px;}h1{margin-top:0;margin-bottom:12px;font-size:1.35em;}.topbar{position:sticky;top:0;z-index:1000;display:flex;flex-direction:column;gap:7px;margin:0 -14px 12px -14px;padding:8px 14px;background:white;border-radius:8px 8px 0 0;box-sizing:border-box;}.header-title{display:flex;align-items:baseline;flex-wrap:wrap;gap:8px;font-size:.95em;line-height:1.3;color:#172033;font-weight:600;}.header-title .app-info{font-weight:normal;color:#5b6472;}.common-heap{font:11px Arial,sans-serif;color:#64748b;line-height:1.2;}.header-controls{display:flex;align-items:center;gap:6px;width:100%;min-width:0;}nav{display:flex;align-items:center;gap:6px;flex:0 1 auto;min-width:0;margin:0;}nav a{display:block;flex:0 1 auto;text-align:center;text-decoration:none;font-weight:500;font-size:.88em;line-height:1.2;padding:6px 9px;border:1px solid #d7dde5;border-radius:6px;background:#f8fafc;color:#263244;margin:0;white-space:nowrap;}nav a.active{background:#e8edf5;border-color:#cbd5e1;color:#172033;}.dashboard{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px;margin-top:10px;}.dashcard{display:block;min-height:58px;padding:10px;border:1px solid #d8dee8;border-radius:7px;text-decoration:none;color:#172033;background:#fff;box-sizing:border-box;}.dashcard strong{display:block;margin-bottom:4px;font-size:.95em;}.dashcard span{display:block;color:#5b6472;font-size:.86em;line-height:1.3;}.home-info{padding:7px 9px;font-size:13px;line-height:1.25;}.home-info-grid{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:4px 18px;}.home-info-col{min-width:0;}.home-info-col .status-good{font-size:inherit;}.language-form{display:flex;align-items:center;justify-content:flex-end;gap:5px;margin:0 0 0 auto;flex:0 0 auto;}.language-form label{display:block;margin:0;white-space:nowrap;font-size:.82em;color:#5b6472;}.language-form select{width:auto;max-width:120px;min-width:0;margin:0;padding:5px 6px;font-size:.85em;}@media(max-width:560px){body{padding:0 8px 8px}.container{padding:10px}.dashboard{grid-template-columns:1fr}.home-info-grid{grid-template-columns:1fr;gap:4px}.topbar{margin:0 -10px 10px -10px;padding:7px 10px}.header-controls{flex-wrap:wrap}.language-form{margin-left:auto}.language-form label{display:none}nav{gap:5px}nav a{padding:6px 7px;font-size:.82em;white-space:normal}.header-title{font-size:.9em}}label{display:block;margin-top:12px;}input,select{width:100%;box-sizing:border-box;padding:7px;margin-top:5px;}button{padding:8px 14px;margin-top:12px;}.info{background:#eee;padding:9px;margin:7px 0;border-radius:5px;}.button{display:inline-flex;align-items:center;justify-content:center;box-sizing:border-box;padding:7px 11px;border:1px solid #d7dde5;border-radius:6px;background:#f8fafc;color:#263244;text-decoration:none;font:inherit;font-size:.88em;font-weight:500;line-height:1.25;text-align:center;cursor:pointer;min-height:34px;}.button:hover{background:#e8edf5;border-color:#cbd5e1;}button{box-sizing:border-box;padding:7px 11px;margin-top:8px;border:1px solid #d7dde5;border-radius:6px;background:#f8fafc;color:#263244;font:inherit;font-size:.88em;font-weight:500;line-height:1.25;min-height:34px;cursor:pointer;}button:hover:not(:disabled){background:#e8edf5;border-color:#cbd5e1;}button:disabled{opacity:.55;cursor:default;}.profile-card{background:#f8fafc;border:1px solid #d8dee8;border-radius:7px;padding:10px;margin:9px 0;}.profile-title{font-size:1.02em;font-weight:600;line-height:1.3;color:#172033;margin-bottom:4px;}.profile-meta{font-size:.86em;line-height:1.4;color:#5b6472;margin:2px 0;}.profile-actions{display:flex;gap:7px;flex-wrap:wrap;margin-top:9px;align-items:center;}.form-actions{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin-top:12px;}.form-actions button{margin-top:0;}.form-actions .button{min-width:82px;}.network-page-title{font-size:1.16em;line-height:1.25;margin-bottom:8px;font-weight:600;}.maintenance-page>.network-page-title{margin:2px 0 12px;}.maintenance-section{margin:0 0 12px;padding:10px;background:#f8fafc;border:1px solid #d8dee8;border-radius:7px;}.maintenance-section h2{font-size:1.02em;line-height:1.3;margin:0 0 7px;color:#172033;}.maintenance-section p{font-size:.9em;line-height:1.4;color:#475569;margin:0 0 8px;}.maintenance-section button{margin-top:2px;}.status-info-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:4px 18px;}.status-info-grid>div{min-width:0;font-size:13px;line-height:1.3;overflow-wrap:anywhere;}.status-info-grid b{color:#263244;}@media(max-width:560px){.status-info-grid{grid-template-columns:1fr;gap:4px;}}.page-intro{font-size:.84em;color:#5b6472;margin:0 0 8px;}.profile-title{font-size:.96em;font-weight:600;line-height:1.25;color:#172033;margin-bottom:3px;}form label{font-size:.86em;color:#263244;margin-top:8px;}form input,form select{font-size:.88em;border:1px solid #cbd5e1;border-radius:5px;background:#fff;}form input:focus,form select:focus{outline:2px solid #dbeafe;border-color:#94a3b8;}.network-info{padding:7px 9px;font-size:13px;line-height:1.25;margin:7px 0;}.network-info h2{font-size:1em;line-height:1.25;margin:0 0 5px;font-weight:600;}.network-info-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:4px 18px;}.network-info small{font-size:inherit;color:#5b6472;}.network-info p{margin:5px 0 0;}.network-form-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:0 14px;}.network-form-grid .field{min-width:0;}.show-password,.inline-checkbox{display:flex;align-items:center;justify-content:flex-start;gap:6px;font-size:.86em;margin-top:5px!important;line-height:1.25;}.show-password input,.inline-checkbox input{flex:0 0 auto;width:auto;margin:0;padding:0;}.profile-actions .button,.profile-actions button{min-height:34px;margin:0;vertical-align:middle;}.profile-actions form{display:flex;align-items:center;margin:0;}.network-subheading{font-size:1.05em;line-height:1.25;margin:14px 0 5px;font-weight:600;color:#172033;}.network-form-grid .field label{margin-top:6px;}.network-form-grid .field input,.network-form-grid .field select{margin-top:3px;}.network-form-grid label{display:block;margin-top:8px;}.network-form-grid input,.network-form-grid select{width:100%;}@media(max-width:560px){.network-form-grid{grid-template-columns:1fr;gap:0;}}@media(max-width:560px){.network-info-grid{grid-template-columns:repeat(2,minmax(0,1fr));gap:4px 10px;}}.network-profile-link{margin:7px 0;}.profile-active{color:#187a35;font-weight:bold;}.profile-delete-form{margin:0;}.network-actions-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(230px,1fr));gap:8px;margin-top:10px;}.network-actions-grid .button{display:block;width:100%;}.warning{background:#fff0c2;padding:9px;margin:7px 0;border-radius:5px;}.scan{background:#eef5ff;padding:9px;margin:7px 0;border-radius:5px;}.wifi-scan-status{margin-top:8px;font-weight:bold;}.wifi-replace-card{display:flex;align-items:flex-start;gap:10px;margin:8px 0;padding:10px;border:1px solid #d4dce8;border-radius:6px;}.wifi-replace-radio{width:auto;margin-top:4px;} .network-replace-actions{display:flex;gap:8px;flex-wrap:wrap;margin-top:14px;}.checkbox-inline-control{width:auto;margin:0 6px 0 0;} .port-forward-warning{margin-top:6px;padding:7px;font-size:.86em;}.service-modal-overlay{display:none;position:fixed;inset:0;background:rgba(0,0,0,.45);z-index:9999;align-items:center;justify-content:center;}.service-modal-panel{background:white;padding:20px;border-radius:8px;max-width:420px;width:90%;}.service-modal-actions{margin-top:15px;}.security-service-form{margin-top:20px;}.ota-file-picker{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin-top:8px;}.ota-file-native{position:absolute;width:1px;height:1px;opacity:.01;}.ota-file-native:focus+.ota-file-name{outline:2px solid #94a3b8;}.ota-status{display:none;}.ota-progress{display:none;width:100%;height:24px;})COMMONCSS";

static const char COMMON_UI_JS[] PROGMEM = R"COMMONUI(
function tr(s){return window.commonTranslate(s);}

// Service page section navigation and protected reset confirmation.
(function(){
 const sections={
  ota:document.getElementById('service-ota'),
  maintenance:document.getElementById('service-maintenance'),
  security:document.getElementById('service-security')
 };
 const hasSections=Object.values(sections).some(Boolean);
 if(hasSections){
  function showSection(){
   const key=location.hash.replace('#','');
   if(!key||!sections[key]){
    Object.keys(sections).forEach(function(name){if(sections[name])sections[name].style.display='';});
    return;
   }
   Object.keys(sections).forEach(function(name){if(sections[name])sections[name].style.display=(name===key?'':'none');});
  }
  window.addEventListener('hashchange',showSection);
  showSection();
 }
})();
// Poll for controller recovery on the restart response page.
(function(){
 if(!document.getElementById('commonRestartPage'))return;
 setTimeout(function(){
  function checkController(){
   fetch('/?_restart='+Date.now(),{cache:'no-store'})
    .then(function(response){if(response.ok)window.location.replace('/');else setTimeout(checkController,500);})
    .catch(function(){setTimeout(checkController,500);});
  }
  checkController();
 },1500);
})();

// OTA upload form behavior shared through COMMON_UI_JS.
(function(){
 const form=document.getElementById('otaForm');
 const file=document.getElementById('otaFile');
 const fileName=document.getElementById('otaFileName');
 if(file&&fileName){file.addEventListener('change',function(){fileName.textContent=file.files.length?file.files[0].name:window.commonTranslateKey('ct.ota.no_file');});}
 const button=document.getElementById('otaButton');
 const status=document.getElementById('otaStatus');
 const progress=document.getElementById('otaProgress');
 if(!form||!file||!button||!status||!progress)return;
 form.addEventListener('submit',function(e){
  e.preventDefault();
  if(!file.files.length)return;
  const f=file.files[0];
  if(!f.name.toLowerCase().endsWith('.bin')){
   status.style.display='block';
   status.innerHTML=window.commonTranslate('Ошибка: выберите файл .bin');
   return;
  }
  button.disabled=true;file.disabled=true;
  status.style.display='block';status.innerHTML=window.commonTranslate('Загрузка прошивки...');
  progress.style.display='block';progress.value=0;
  const xhr=new XMLHttpRequest();
  xhr.open('POST','/ota-upload?size='+encodeURIComponent(f.size),true);
  xhr.upload.addEventListener('progress',function(ev){
   if(ev.lengthComputable){const p=Math.round(ev.loaded/ev.total*100);progress.value=p;status.innerHTML=window.commonTranslate('Загрузка прошивки: ')+p+'%';}
  });
  xhr.onreadystatechange=function(){
   if(xhr.readyState!==4)return;
   if(xhr.status===200){
    form.style.display='none';progress.style.display='none';status.style.display='block';
    status.innerHTML='<h2>OTA обновление успешно завершено.</h2><p id="otaRestartMessage">Контроллер перезапускается...</p>';
    setTimeout(function(){
     function waitForController(){
      fetch('/?_ota='+Date.now(),{cache:'no-store'}).then(function(response){
       if(response.ok)window.location.replace('/ota');else setTimeout(waitForController,1000);
      }).catch(function(){setTimeout(waitForController,1000);});
     }
     waitForController();
    },2500);
   }else{status.innerHTML='Ошибка OTA: HTTP '+xhr.status+'<br>'+xhr.responseText;button.disabled=false;file.disabled=false;}
  };
  xhr.onerror=function(){status.innerHTML='Соединение с контроллером прервано. Проверьте состояние контроллера.';};
  const data=new FormData();data.append('firmware',f,f.name);xhr.send(data);
 });
})();

window.requestServiceAction=function(action,message){
 if(!confirm(message))return;
 const modal=document.getElementById('serviceActionModal');
 const form=document.getElementById('serviceActionForm');
 const text=document.getElementById('serviceActionText');
 const password=document.getElementById('serviceActionPassword');
 if(!modal||!form||!text||!password)return;
 form.action=action;
 text.innerText=window.commonTranslate('Для выполнения этой операции требуется сервисный пароль.');
 password.value='';
 modal.style.display='flex';
 password.focus();
};

// Shared service-page actions use data attributes instead of inline handlers.
document.addEventListener('click',function(e){
 const nav=e.target.closest('[data-common-nav]');
 if(nav){window.location.href=nav.dataset.commonNav;return;}
 const action=e.target.closest('[data-service-action]');
 if(action){window.requestServiceAction(action.dataset.serviceAction,action.dataset.serviceMessage||'Подтвердить операцию?');return;}
 const close=e.target.closest('[data-close-modal]');
 if(close){const modal=document.getElementById(close.dataset.closeModal);if(modal)modal.style.display='none';}
});

document.addEventListener('change',function(e){
 const select=e.target.closest('[data-submit-on-change]');
 if(select&&select.form)select.form.submit();
});

document.addEventListener('submit',function(e){
 const form=e.target.closest('form[data-profile-delete]');
 if(!form)return;
 e.preventDefault();
 if(!confirm('Удалить профиль?'))return;
 const password=prompt('Сервисный пароль');
 if(!password)return;
 const hidden=document.createElement('input');
 hidden.type='hidden';hidden.name='servicePassword';hidden.value=password;
 form.appendChild(hidden);
 HTMLFormElement.prototype.submit.call(form);
});

// Keep original strings so switching/re-running translation never translates
// an already translated string back and forth.
const originalText=new WeakMap();
const originalAttrs=new WeakMap();
let originalTitle=document.title;
function translate(){
 const w=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT);
 let n;while(n=w.nextNode()){
  if(!n.parentElement||['SCRIPT','STYLE'].includes(n.parentElement.tagName))continue;
  if(!originalText.has(n))originalText.set(n,n.nodeValue);
  const source=originalText.get(n);const trimmed=source.trim();if(!trimmed)continue;
  const val=tr(trimmed);const rendered=source.replace(trimmed,val);
  if(n.nodeValue!==rendered)n.nodeValue=rendered;
 }
 document.querySelectorAll('[placeholder],[title],button,input[type=submit],input[type=button]').forEach(e=>{
  let attrs=originalAttrs.get(e);if(!attrs){attrs={};originalAttrs.set(e,attrs);}
  ['placeholder','title','value'].forEach(a=>{if(e.hasAttribute(a)){
   if(!(a in attrs))attrs[a]=e.getAttribute(a);
   const source=attrs[a];const v=tr(source);if(e.getAttribute(a)!==v)e.setAttribute(a,v);
  }});
 });
 const t=tr(originalTitle);if(document.title!==t)document.title=t;
}
translate();
new MutationObserver(()=>translate()).observe(document.body,{subtree:true,childList:true,characterData:true,attributes:true,attributeFilter:['placeholder','title','value']});

// COMMON heap monitor: update the shared header without page reloads.
function updateCommonHeap(){
 const a=document.getElementById('commonHeap');if(!a)return;
 fetch('/common/heap',{cache:'no-store',credentials:'same-origin'})
  .then(r=>{if(!r.ok)throw new Error('HTTP '+r.status);return r.json();})
  .then(v=>{a.textContent='Heap '+Math.round(v.free/1024)+' KB | Min '+Math.round(v.min/1024)+' KB | Block '+Math.round(v.block/1024)+' KB | App stack '+v.appStack+' | Q overflow '+v.queueOverflow;})
  .catch(()=>{a.textContent='Heap: —';});
}
if(document.getElementById('commonHeap')){
 updateCommonHeap();
}

// Shared Wi-Fi scan submit feedback used by /network-new.
function startWifiScan(){
 const b=document.getElementById('networkScanButton');
 const s=document.getElementById('wifiScanStatus');
 if(b){b.disabled=true;b.innerText=window.commonTranslate('Сканирование...');}
 if(s){s.innerText=window.commonTranslate('Идёт сканирование Wi-Fi сетей...');}
}

// Enable saving a Wi-Fi profile only when its settings have changed.
(function(){
 const f=document.getElementById('profileForm');
 const b=document.getElementById('profileSave');
 if(!f||!b)return;
 const fields=()=>Array.from(f.querySelectorAll('input:not([type=hidden]),select'));
 const initial=fields().map(x=>x.value);
 function changed(){
  const current=fields();
  b.disabled=!current.some((x,i)=>x.name!=='servicePassword'&&x.value!==initial[i]);
 }
 f.querySelectorAll('input,select').forEach(x=>x.addEventListener('input',changed));
 f.querySelectorAll('input,select').forEach(x=>x.addEventListener('change',changed));
})();


// Network setup form behavior shared through COMMON_UI_JS.
(function(){
 const form=document.getElementById('networkForm');
 if(!form)return;
 const selectedDisplay=document.getElementById('selectedSsidDisplay');
 const selectedSecurityDisplay=document.getElementById('selectedSecurityDisplay');
 const wifiSelect=document.getElementById('wifiSelect');
 const manualSsid=document.getElementById('manualSsid');
 const password=document.getElementById('wifiPassword');
 const dhcpField=document.getElementById('dhcp');
 const ipField=document.getElementById('staticIp');
 const maskField=document.getElementById('subnetMask');
 const gatewayField=document.getElementById('gateway');
 const dnsField=document.getElementById('dns');
 const portForwardField=document.getElementById('portForward');
 const externalIpField=document.getElementById('externalIp');
 const externalPortField=document.getElementById('externalPort');
 const portForwardWarning=document.getElementById('portForwardWarning');
 const saveButton=document.getElementById('networkSaveButton');
 const serviceModal=document.getElementById('serviceModal');
 const servicePasswordField=document.getElementById('networkServicePassword');
 const serviceConfirmButton=document.getElementById('serviceConfirmButton');
 const serviceCancelButton=document.getElementById('serviceCancelButton');
 const showPassword=document.getElementById('showWifiPassword');
 if(!selectedDisplay||!manualSsid||!password||!dhcpField||!ipField||!maskField||
    !gatewayField||!dnsField||!portForwardField||!externalIpField||
    !externalPortField||!saveButton||!serviceModal||!servicePasswordField||
    !serviceConfirmButton||!serviceCancelButton)return;

 const savedSsid=selectedDisplay.value;
 const savedDhcp=dhcpField.value==='1';
 const savedIp=ipField.value;
 const savedMask=maskField.value;
 const savedGateway=gatewayField.value;
 const savedDns=dnsField.value;
 const savedPortForward=portForwardField.checked;
 const savedExternalIp=externalIpField.value;
 const savedExternalPort=externalPortField.value;

 function updateStaticFields(){
  const disabled=(dhcpField.value==='1');
  ipField.disabled=disabled;maskField.disabled=disabled;
  gatewayField.disabled=disabled;dnsField.disabled=disabled;
 }
 function updatePortForwardFields(){
  const enabled=portForwardField.checked;
  externalIpField.disabled=!enabled;externalPortField.disabled=!enabled;
  if(portForwardWarning)portForwardWarning.style.display=enabled?'block':'none';
 }
 function updateSaveButton(){
  const selected=(wifiSelect&&wifiSelect.value)?wifiSelect.value:manualSsid.value;
  const newNetwork=(selected!==savedSsid);
  const passwordChanged=(password.value.length>0);
  const modeChanged=(dhcpField.value!==(savedDhcp?'1':'0'));
  const staticChanged=(ipField.value!==savedIp||maskField.value!==savedMask||gatewayField.value!==savedGateway||dnsField.value!==savedDns);
  const portForwardChanged=(portForwardField.checked!==savedPortForward||externalIpField.value!==savedExternalIp||externalPortField.value!==savedExternalPort);
  const manualChanged=(manualSsid.value.length>0);
  saveButton.disabled=!(newNetwork||passwordChanged||modeChanged||staticChanged||portForwardChanged||manualChanged);
 }
 function updateSelectedSecurity(){
  if(!selectedSecurityDisplay)return;
  if(wifiSelect&&wifiSelect.selectedIndex>0){
   const option=wifiSelect.options[wifiSelect.selectedIndex];
   selectedSecurityDisplay.value=option.dataset.security||window.commonTranslate('Не определена');
  }else{
   selectedSecurityDisplay.value=window.commonTranslate('Не определена');
  }
 }
 function selectNetwork(value){
  selectedDisplay.value=value;
  if(value!==savedSsid){
   password.value='';manualSsid.value='';dhcpField.value='1';
   ipField.value='';maskField.value='';gatewayField.value='';dnsField.value='';
   portForwardField.checked=false;externalIpField.value='';externalPortField.value='';
  }else{
   password.value='';manualSsid.value='';dhcpField.value=savedDhcp?'1':'0';
   ipField.value=savedIp;maskField.value=savedMask;gatewayField.value=savedGateway;dnsField.value=savedDns;
   portForwardField.checked=savedPortForward;externalIpField.value=savedExternalIp;externalPortField.value=savedExternalPort;
  }
  updateStaticFields();updatePortForwardFields();updateSelectedSecurity();updateSaveButton();
 }
 if(wifiSelect)wifiSelect.addEventListener('change',function(){selectNetwork(this.value);});
 manualSsid.addEventListener('input',function(){
  if(manualSsid.value!==savedSsid){
   selectedDisplay.value='';
   if(selectedSecurityDisplay)selectedSecurityDisplay.value=window.commonTranslate('Не определена');
   password.value='';dhcpField.value='1';
   ipField.value='';maskField.value='';gatewayField.value='';dnsField.value='';
   portForwardField.checked=false;externalIpField.value='';externalPortField.value='';
   updateStaticFields();updatePortForwardFields();
  }
  updateSaveButton();
 });
 password.addEventListener('input',updateSaveButton);
 dhcpField.addEventListener('change',function(){updateStaticFields();updateSaveButton();});
 ipField.addEventListener('input',updateSaveButton);
 maskField.addEventListener('input',updateSaveButton);
 gatewayField.addEventListener('input',updateSaveButton);
 dnsField.addEventListener('input',updateSaveButton);
 portForwardField.addEventListener('change',function(){updatePortForwardFields();updateSaveButton();});
 externalIpField.addEventListener('input',updateSaveButton);
 externalPortField.addEventListener('input',updateSaveButton);
 if(showPassword)showPassword.addEventListener('change',function(){password.type=this.checked?'text':'password';});
 form.addEventListener('submit',function(e){
  e.preventDefault();
  serviceModal.style.display='flex';
  servicePasswordField.value='';
  servicePasswordField.focus();
 });
 serviceCancelButton.addEventListener('click',function(){serviceModal.style.display='none';});
 serviceConfirmButton.addEventListener('click',function(){
  if(!servicePasswordField.value){servicePasswordField.focus();return;}
  if(dhcpField.value==='1'){ipField.disabled=false;maskField.disabled=false;gatewayField.disabled=false;dnsField.disabled=false;}
  const hidden=document.createElement('input');
  hidden.type='hidden';hidden.name='servicePassword';hidden.value=servicePasswordField.value;
  form.appendChild(hidden);
  form.submit();
 });
 updateStaticFields();updatePortForwardFields();updateSelectedSecurity();updateSaveButton();
})();
(function(){
 const form=document.getElementById('networkScanForm');
 if(form)form.addEventListener('submit',function(){startWifiScan();});
})();
)COMMONUI";



// ============================================================
// COMMON — CONSTANTS
// ============================================================

const char* FIRMWARE_VERSION = "1.1.0";

// APPLICATION-provided optional text shown in the COMMON header.
static String commonAppHeaderInfo = "";

const char* COMMON_NVS_NAME = "common";
const char* APP_NVS_NAME    = "application";

const char* DEFAULT_WEB_PASSWORD = "admin";
const char* DEFAULT_SERVICE_PASSWORD = "service";
const size_t MIN_PASSWORD_LENGTH = 4;

// ------------------------------------------------------------
// Setup / Recovery AP
// ------------------------------------------------------------

const char* AP_PASSWORD = "admin123";

IPAddress apIP(192, 168, 4, 1);
IPAddress apGateway(192, 168, 4, 1);
IPAddress apSubnet(255, 255, 255, 0);

// ------------------------------------------------------------
// Wi-Fi connection
// ------------------------------------------------------------

const int WIFI_MAX_ATTEMPTS = 5;
const int WIFI_ATTEMPT_DELAY = 3000;

// ------------------------------------------------------------
// Wi-Fi scan
// ------------------------------------------------------------

const int MAX_WIFI_NETWORKS = 8;

// ============================================================
// COMMON — PERSISTENT WI-FI PROFILES
// Kept in a dedicated NVS namespace, independent from COMMON and APPLICATION.
// ============================================================

const char* WIFI_PROFILES_NVS_NAME = "wifiProfiles";
const uint8_t MAX_SAVED_WIFI_PROFILES = 5;

struct SavedWiFiProfile
{
    String ssid;
    String password;
    bool dhcp;
    String ip;
    String subnet;
    String gateway;
    String dns;
};

SavedWiFiProfile savedWiFiProfiles[MAX_SAVED_WIFI_PROFILES];
uint8_t savedWiFiProfileCount = 0;
bool savedWiFiProfilesInitialized = false;
bool wifiProfilesStorageReady = false;

// Active committed A/B bank. Failed writes never replace this bank.
int8_t activeWiFiProfileBank = -1;
uint32_t activeWiFiProfileGeneration = 0;

// Temporary RAM-only configuration while the user chooses which saved
// profile to replace. It is intentionally not written to NVS until confirmed.
struct PendingWiFiSave
{
    bool valid = false;
    String ssid;
    String password;
    bool dhcp = true;
    String ip;
    String subnet;
    String gateway;
    String dns;
    bool portForward = false;
    String externalIp;
    uint16_t externalPort = 0;
};

PendingWiFiSave pendingWiFiSave;

void loadWiFiProfiles();
bool saveWiFiProfiles();
int findWiFiProfile(const String& ssid);
void moveWiFiProfileToFront(uint8_t index);
bool saveCurrentWiFiProfile(int replacementIndex = -1);
bool connectToSavedWiFiProfiles(bool keepAP = false);
void handleWiFiProfileEdit();
void handleWiFiProfileDelete();
bool requireServiceAuth();
void beginHtmlStreamResponse(int status = 200);
bool clearWiFiProfiles();



// ============================================================
// COMMON — OBJECTS
// ============================================================

WebServer server(80);

// COMMON lifecycle state. Updated only by setup()/loop() context.
enum class CommonLifecycleState : uint8_t { BOOTING, NETWORK_READY, WEB_READY, DEGRADED, FAULTED, STOPPED };
#include "ct_application_lifecycle.h"
#include "ct_application_runtime_control.h"

static CommonLifecycleState commonLifecycleState = CommonLifecycleState::BOOTING;
static ApplicationLifecycleState applicationLifecycleState = ApplicationLifecycleState::NOT_STARTED;
static uint32_t applicationStateChangedAtMs = 0;
static int applicationLastErrorCode = 0;

// APPLICATION runtime resources. Queue items are fixed-size and reports are
// sent without waiting, so APPLICATION can never block COMMON through this API.
enum class ApplicationRuntimeReportType : uint8_t
{
    LIFECYCLE_STATE,
    SETUP_COMPLETED
};

struct ApplicationLifecycleReport
{
    ApplicationRuntimeReportType type;
    ApplicationLifecycleState state;
    int errorCode;
};

static QueueHandle_t applicationLifecycleQueue = nullptr;
static TaskHandle_t applicationTaskHandle = nullptr;
static volatile uint32_t applicationLifecycleQueueOverflowCount = 0;
static volatile uint32_t applicationSetupCount = 0;
static volatile uint32_t applicationLoopCount = 0;
static volatile uint32_t applicationLastLoopAtMs = 0;
static ApplicationRuntimeControlState applicationRuntimeControlState =
    ApplicationRuntimeControlState::NOT_CREATED;

static const UBaseType_t APPLICATION_LIFECYCLE_QUEUE_LENGTH = 4;
// Keep APPLICATION setup/loop stack comparable to the Arduino setup task used by the working COMMON baseline.
static const uint32_t APPLICATION_TASK_STACK_BYTES = 4096;
static const UBaseType_t APPLICATION_TASK_PRIORITY = 1;
static const uint32_t APPLICATION_TASK_YIELD_MS = 1;
// COMMON declares APPLICATION stalled if its loop heartbeat is older than this.
// Long-running appLoop() operations must be split or report progress in a future step.
static const uint32_t APPLICATION_HEARTBEAT_TIMEOUT_MS = 10000;
static bool applicationHeartbeatFaultReported = false;
static volatile bool applicationHeartbeatTestFreeze = false;
static volatile bool applicationUnexpectedExitRequested = false;
static volatile bool applicationTaskExited = false;

// One fixed-size mailbox bridges COMMON HTTP context and the existing
// APPLICATION worker. It adds no task, queue, timer or heap allocation.
static portMUX_TYPE applicationWebActionMux = portMUX_INITIALIZER_UNLOCKED;
static CommonApplicationWebAction applicationWebAction = {};
alignas(8) static uint8_t applicationWebActionResponse[COMMON_APP_WEB_ACTION_RESPONSE_CAPACITY] = {};
static size_t applicationWebActionResponseLength = 0;
static uint8_t applicationWebActionResponseType = 0;

static CommonApplicationWebActionState applicationWebActionState = CommonApplicationWebActionState::EMPTY;
static uint32_t applicationWebActionNextSequence = 0;

// Single borrowed-buffer upload mailbox. COMMON never performs filesystem I/O;
// the APPLICATION worker consumes each event and acknowledges it before the
// HTTP upload callback releases the WebServer buffer.
static portMUX_TYPE applicationFileUploadMux = portMUX_INITIALIZER_UNLOCKED;
static CommonAppFileUploadRequest applicationFileUploadRequest = {};
enum class CommonAppFileUploadState : uint8_t { IDLE, PENDING, PROCESSING, COMPLETE, FAILED };
static CommonAppFileUploadState applicationFileUploadState = CommonAppFileUploadState::IDLE;
static uint32_t applicationFileUploadSequence = 0;
static uint32_t applicationFileUploadNextSequence = 0;

// Temporary USB Serial test console for Runtime step 2 hardware validation.
// Set to 0 after physical testing; it adds no network control endpoints.
#define CT_RUNTIME_TEST_CONSOLE 0

static const int APPLICATION_ERROR_QUEUE_CREATE = 1001;
static const int APPLICATION_ERROR_TASK_CREATE = 1002;
static const int APPLICATION_ERROR_HEARTBEAT_TIMEOUT = 1003;
static const int APPLICATION_ERROR_TASK_EXITED = 1004;

// APPLICATION-to-COMMON reporting boundary.
// This function is intended for APPLICATION task context, not ISR context.
// Error code 0 means no active error; positive values are application-defined.
bool commonReportApplicationState(ApplicationLifecycleState state, int errorCode)
{
    if (errorCode < 0 || applicationLifecycleQueue == nullptr)
    {
        return false;
    }

    const ApplicationLifecycleReport report = {
        ApplicationRuntimeReportType::LIFECYCLE_STATE,
        state,
        errorCode
    };

    if (xQueueSend(applicationLifecycleQueue, &report, 0) != pdPASS)
    {
        // Single APPLICATION producer; aligned 32-bit counter.
        ++applicationLifecycleQueueOverflowCount;
        return false;
    }

    return true;
}

// APPLICATION reports successful return from appSetup() through the same
// bounded queue. COMMON alone changes the authoritative runtime control state.
static bool commonReportApplicationSetupComplete()
{
    if (applicationLifecycleQueue == nullptr)
    {
        return false;
    }

    const ApplicationLifecycleReport report = {
        ApplicationRuntimeReportType::SETUP_COMPLETED,
        ApplicationLifecycleState::STARTING,
        0
    };

    if (xQueueSend(applicationLifecycleQueue, &report, 0) != pdPASS)
    {
        ++applicationLifecycleQueueOverflowCount;
        return false;
    }

    return true;
}

// COMMON alone applies reports and changes authoritative lifecycle fields.
static bool commonApplyApplicationState(
    ApplicationLifecycleState state,
    int errorCode
)
{
    return commonApplyApplicationStateReport(
        applicationLifecycleState,
        applicationLastErrorCode,
        applicationStateChangedAtMs,
        state,
        errorCode,
        millis()
    );
}

// COMMON-context heartbeat monitor. This detects a task that stops
// completing appLoop(); it does not forcibly terminate or recreate the task.
static void commonMonitorApplicationHeartbeat()
{
    if (applicationRuntimeControlState != ApplicationRuntimeControlState::ACTIVE
        || applicationTaskHandle == nullptr
        || applicationHeartbeatFaultReported)
    {
        return;
    }

    const uint32_t lastLoopAt = applicationLastLoopAtMs;
    if (lastLoopAt == 0
        || static_cast<uint32_t>(millis() - lastLoopAt) <= APPLICATION_HEARTBEAT_TIMEOUT_MS)
    {
        return;
    }

    ApplicationRuntimeControlState nextState = applicationRuntimeControlState;
    if (!commonGetNextApplicationRuntimeControlState(
            applicationRuntimeControlState,
            ApplicationRuntimeControlEvent::TASK_FAILED,
            nextState))
    {
        return;
    }

    applicationRuntimeControlState = nextState;
    applicationHeartbeatFaultReported = true;
    commonApplyApplicationState(
        ApplicationLifecycleState::FAULTED,
        APPLICATION_ERROR_HEARTBEAT_TIMEOUT
    );

    Serial.println("APPLICATION runtime FAULTED: heartbeat timeout.");
    Serial.print("Last APPLICATION loop at ms: ");
    Serial.println(lastLoopAt);
}

// Detect a worker that exited without the cooperative STOPPED handshake.
// The worker sets this flag immediately before self-deleting; COMMON then
// invalidates the old handle and records a fault without touching a stale TCB.
static void commonMonitorApplicationTaskExit()
{
    if (!applicationTaskExited)
    {
        return;
    }

    applicationTaskExited = false;
    applicationTaskHandle = nullptr;

    ApplicationRuntimeControlState nextState = applicationRuntimeControlState;
    if (commonGetNextApplicationRuntimeControlState(
            applicationRuntimeControlState,
            ApplicationRuntimeControlEvent::TASK_FAILED,
            nextState))
    {
        applicationRuntimeControlState = nextState;
        commonApplyApplicationState(
            ApplicationLifecycleState::FAULTED,
            APPLICATION_ERROR_TASK_EXITED
        );
        Serial.println("APPLICATION runtime FAULTED: task exited unexpectedly.");
    }
}

// COMMON alone applies reports and changes authoritative lifecycle fields.
static void commonProcessApplicationLifecycleReports()
{
    if (applicationLifecycleQueue == nullptr)
    {
        return;
    }

    ApplicationLifecycleReport report;

    while (xQueueReceive(applicationLifecycleQueue, &report, 0) == pdPASS)
    {
        if (report.type == ApplicationRuntimeReportType::SETUP_COMPLETED)
        {
            ApplicationRuntimeControlState nextState =
                applicationRuntimeControlState;

            if (commonGetNextApplicationRuntimeControlState(
                    applicationRuntimeControlState,
                    ApplicationRuntimeControlEvent::SETUP_COMPLETED,
                    nextState))
            {
                applicationRuntimeControlState = nextState;
                Serial.println("APPLICATION runtime state: ACTIVE.");
            }
            else if (applicationRuntimeControlState
                     != ApplicationRuntimeControlState::STOP_REQUESTED)
            {
                Serial.println("APPLICATION setup-complete event rejected.");
            }

            continue;
        }

        if (!commonApplyApplicationState(report.state, report.errorCode))
        {
            Serial.println("APPLICATION lifecycle report rejected by COMMON.");
            continue;
        }

        // A STOPPED lifecycle report is the worker's acknowledgement that
        // appStop() has completed. Only COMMON advances the control state.
        if (report.state == ApplicationLifecycleState::STOPPED)
        {
            // During FAULTED recovery, REQUEST_RESTART has already moved the
            // control state to STARTING. The worker consumed the first
            // notification to leave appLoop(); release its wait after appStop().
            if (applicationRuntimeControlState == ApplicationRuntimeControlState::STARTING)
            {
                // During recovery the worker is waiting for an explicit
                // restart notification. A failed appStop must leave it
                // blocked and expose FAULTED instead of restarting on a
                // resource that may still be owned.
                if (report.errorCode > 0)
                {
                    ApplicationRuntimeControlState failedState =
                        applicationRuntimeControlState;
                    if (commonGetNextApplicationRuntimeControlState(
                            applicationRuntimeControlState,
                            ApplicationRuntimeControlEvent::TASK_FAILED,
                            failedState))
                    {
                        applicationRuntimeControlState = failedState;
                    }
                    commonApplyApplicationState(
                        ApplicationLifecycleState::FAULTED, report.errorCode);
                    Serial.println("APPLICATION recovery blocked: appStop failed.");
                    continue;
                }

                // STOPPED is an internal recovery handshake, not the final
                // lifecycle state of the requested restart.
                commonApplyApplicationState(ApplicationLifecycleState::STARTING, 0);
                xTaskNotifyGive(applicationTaskHandle);
                Serial.println("APPLICATION recovery: worker stopped; restart released.");
                continue;
            }

            ApplicationRuntimeControlState nextState =
                applicationRuntimeControlState;

            if (commonGetNextApplicationRuntimeControlState(
                    applicationRuntimeControlState,
                    ApplicationRuntimeControlEvent::STOP_COMPLETED,
                    nextState))
            {
                applicationRuntimeControlState = nextState;
            }
            else
            {
                Serial.println("APPLICATION STOPPED acknowledgement rejected.");
            }

            if (report.errorCode > 0)
            {
                // STOP_COMPLETED moves worker control to STOPPED. A failed
                // cleanup must also move that control state to FAULTED so a
                // later explicit restart follows the recovery path.
                ApplicationRuntimeControlState failedState =
                    applicationRuntimeControlState;
                if (commonGetNextApplicationRuntimeControlState(
                        applicationRuntimeControlState,
                        ApplicationRuntimeControlEvent::TASK_FAILED,
                        failedState))
                {
                    applicationRuntimeControlState = failedState;
                }
                commonApplyApplicationState(
                    ApplicationLifecycleState::FAULTED, report.errorCode);
                Serial.println("APPLICATION stop cleanup failed.");
            }
        }
    }
}

static const char* commonApplicationStateName()
{
    switch (applicationLifecycleState)
    {
        case ApplicationLifecycleState::NOT_SELECTED: return "NOT_SELECTED";
        case ApplicationLifecycleState::NOT_STARTED: return "NOT_STARTED";
        case ApplicationLifecycleState::STARTING: return "STARTING";
        case ApplicationLifecycleState::RUNNING: return "RUNNING";
        case ApplicationLifecycleState::DEGRADED: return "DEGRADED";
        case ApplicationLifecycleState::FAULTED: return "FAULTED";
        case ApplicationLifecycleState::STOPPED: return "STOPPED";
        default: return "UNKNOWN";
    }
}

static const char* commonLifecycleStateName()
{
    switch (commonLifecycleState)
    {
        case CommonLifecycleState::BOOTING: return "BOOTING";
        case CommonLifecycleState::NETWORK_READY: return "NETWORK_READY";
        case CommonLifecycleState::WEB_READY: return "WEB_READY";
        case CommonLifecycleState::DEGRADED: return "DEGRADED";
        case CommonLifecycleState::FAULTED: return "FAULTED";
        case CommonLifecycleState::STOPPED: return "STOPPED";
        default: return "UNKNOWN";
    }
}

// WebServer lifecycle state
static bool commonWebRoutesRegistered = false;
static bool commonWebServerStarted = false;

// Wi-Fi recovery state. Event callbacks only set flags; all WebServer
// operations are performed later from loop() in the Arduino task.
static volatile bool commonWifiHadIP = false;
static volatile bool commonWifiDisconnectedAfterIP = false;
static volatile bool commonWifiRecoveryPending = false;
static volatile uint16_t commonWifiLastDisconnectReason = 0;
static uint32_t commonWebRecoveryCount = 0;

enum class CommonWiFiRecoveryState : uint8_t
{
    IDLE,
    WAITING,
    CONNECTING,
    RECOVERY_WAIT
};

static CommonWiFiRecoveryState commonWifiRecoveryState = CommonWiFiRecoveryState::IDLE;
static uint8_t commonWifiRecoveryProfileIndex = 0;
static uint32_t commonWifiRecoveryStartedAt = 0;
static uint32_t commonWifiRecoveryNextAttemptAt = 0;

static const uint32_t COMMON_WIFI_RECONNECT_DELAY_MS = 1500;
static const uint32_t COMMON_WIFI_PROFILE_TIMEOUT_MS = 15000;
static const uint32_t COMMON_WIFI_PROFILE_RETRY_DELAY_MS = 300;
static const uint32_t COMMON_WIFI_RECOVERY_RETRY_INTERVAL_MS = 30000;

void commonWiFiEventHandler(WiFiEvent_t event, WiFiEventInfo_t info);
void commonProcessWiFiRecovery();
void commonStartWiFiRecoveryAttempt();
void commonFinishWiFiRecovery();

Preferences commonNVS;
Preferences appNVS;


// ============================================================
// COMMON — CONFIGURATION VARIABLES
// ============================================================

// Device identity
String deviceId;
String serialNumber;
String deviceName;
String controllerType;

// Wi-Fi
String wifiSsid;
String wifiPassword;

// Web authentication
String webPassword;
String servicePassword;

bool dhcp = true;

String staticIp;
String subnetMask;
String gateway;
String dns;

// External access through port forwarding
bool portForwardEnabled = false;
String externalIp;
uint16_t externalPort = 0;

// Configuration state
bool commonConfigured = false;

// COMMON NVS may be written only after a successful load or an explicit clear.
bool commonConfigReadyForWrite = false;

// COMMON interface language: en (default), uk, ru
String uiLanguage = "en";

const char* commonLocalizationCurrentLocale()
{
    return commonLocalizationLanguageAt(commonLocalizationLocaleIndex(uiLanguage.c_str()));
}

bool commonLocalizationHasLocale(const char* locale)
{
    if (locale == nullptr) return false;
    for (size_t i = 0; i < CT_LOCALIZATION_LANGUAGE_COUNT; ++i)
    {
        const char* candidate = reinterpret_cast<const char*>(
            pgm_read_ptr(&CT_LOCALIZATION_LANGUAGES[i]));
        if (candidate != nullptr && strcmp(locale, candidate) == 0) return true;
    }
    return false;
}

size_t commonLocalizationLocaleIndex(const char* locale)
{
    if (locale == nullptr) return 0;
    for (size_t i = 0; i < CT_LOCALIZATION_LANGUAGE_COUNT; ++i)
    {
        const char* candidate = reinterpret_cast<const char*>(
            pgm_read_ptr(&CT_LOCALIZATION_LANGUAGES[i]));
        if (candidate != nullptr && strcmp(locale, candidate) == 0) return i;
    }
    return 0;
}

const char* commonLocalizationLanguageAt(size_t index)
{
    if (index >= CT_LOCALIZATION_LANGUAGE_COUNT) return nullptr;
    return reinterpret_cast<const char*>(
        pgm_read_ptr(&CT_LOCALIZATION_LANGUAGES[index]));
}

const char* commonLocalizationTranslate(const char* key, const char* locale)
{
    if (key == nullptr) return "";
    size_t first = 0;
    size_t last = CT_LOCALIZATION_COUNT;
    while (first < last)
    {
        const size_t middle = first + (last - first) / 2;
        const CtLocalizationRecord* record = &CT_LOCALIZATION_RECORDS[middle];
        const char* storedKey = reinterpret_cast<const char*>(
            pgm_read_ptr(&record->key));
        const int comparison = strcmp(key, storedKey);
        if (comparison == 0)
        {
            const size_t language = commonLocalizationLocaleIndex(locale);
            return reinterpret_cast<const char*>(
                pgm_read_ptr(&record->values[language]));
        }
        if (comparison < 0) last = middle;
        else first = middle + 1;
    }
    return key;
}

const char* commonLocalizationTranslate(const char* key)
{
    return commonLocalizationTranslate(key, commonLocalizationCurrentLocale());
}


// Current operating mode
String currentMode;

// Web session token. A new token is generated on every boot.
String webSessionToken;



// ============================================================
// COMMON — WI-FI SCAN RESULTS
// ============================================================

struct WiFiNetwork
{
    String ssid;
    int32_t rssi;
    uint8_t channel;
    wifi_auth_mode_t encryption;
};

WiFiNetwork wifiNetworks[MAX_WIFI_NETWORKS];

int wifiNetworkCount = 0;

bool wifiScanAvailable = false;


// ============================================================
// COMMON — OTA STATE
// ============================================================

bool otaUploadStarted = false;
bool otaUploadSuccess = false;
bool otaUploadError = false;
bool otaRestartPending = false;
unsigned long otaRestartAt = 0;

bool configResetRestartPending = false;
unsigned long configResetRestartAt = 0;

bool networkRestartPending = false;
unsigned long networkRestartAt = 0;
String otaErrorMessage;


// ============================================================
// COMMON — FORWARD DECLARATIONS
// ============================================================

// NVS
void loadCommonConfig();
bool saveCommonConfig();
bool resetCommonConfig();

// Device identity

// ============================================================
// COMMON — WI-FI PROFILE STORAGE
// ============================================================

int findWiFiProfile(const String& ssid)
{
    for (uint8_t i = 0; i < savedWiFiProfileCount; ++i)
    {
        if (savedWiFiProfiles[i].ssid == ssid) return (int)i;
    }
    return -1;
}

// Build short Preferences keys. All keys stay within the 15-character limit.
void makeWiFiProfileKey(char* key, size_t keySize, char bank, const char* field, uint8_t index = 255)
{
    if (index == 255) snprintf(key, keySize, "%c_%s", bank, field);
    else snprintf(key, keySize, "%c_%s%u", bank, field, (unsigned)index);
}

bool readWiFiProfileBank(Preferences& p, char bank, SavedWiFiProfile* profiles,
                         uint8_t& profileCount, uint32_t& generation)
{
    char key[16];
    makeWiFiProfileKey(key, sizeof(key), bank, "valid");
    if (!p.getBool(key, false)) return false;

    makeWiFiProfileKey(key, sizeof(key), bank, "gen");
    if (!p.isKey(key)) return false;
    generation = p.getUInt(key, 0);
    makeWiFiProfileKey(key, sizeof(key), bank, "count");
    if (!p.isKey(key)) return false;
    profileCount = p.getUChar(key, 0);
    if (profileCount > MAX_SAVED_WIFI_PROFILES) return false;

    for (uint8_t i = 0; i < profileCount; ++i)
    {
        char ssidKey[16], passKey[16], dhcpKey[16];
        char ipKey[16], maskKey[16], gwKey[16], dnsKey[16];
        makeWiFiProfileKey(ssidKey, sizeof(ssidKey), bank, "ssid", i);
        makeWiFiProfileKey(passKey, sizeof(passKey), bank, "pass", i);
        makeWiFiProfileKey(dhcpKey, sizeof(dhcpKey), bank, "dhcp", i);
        makeWiFiProfileKey(ipKey, sizeof(ipKey), bank, "ip", i);
        makeWiFiProfileKey(maskKey, sizeof(maskKey), bank, "mask", i);
        makeWiFiProfileKey(gwKey, sizeof(gwKey), bank, "gw", i);
        makeWiFiProfileKey(dnsKey, sizeof(dnsKey), bank, "dns", i);

        if (!p.isKey(ssidKey) || !p.isKey(passKey) || !p.isKey(dhcpKey) ||
            !p.isKey(ipKey) || !p.isKey(maskKey) || !p.isKey(gwKey) || !p.isKey(dnsKey))
            return false;

        profiles[i].ssid = p.getString(ssidKey, "");
        profiles[i].password = p.getString(passKey, "");
        profiles[i].dhcp = p.getBool(dhcpKey, true);
        profiles[i].ip = p.getString(ipKey, "");
        profiles[i].subnet = p.getString(maskKey, "");
        profiles[i].gateway = p.getString(gwKey, "");
        profiles[i].dns = p.getString(dnsKey, "");
        if (profiles[i].ssid.length() == 0) return false;
    }
    return true;
}

bool saveWiFiProfiles()
{
    if (!wifiProfilesStorageReady)
    {
        Serial.println("ERROR: Wi-Fi profile write blocked because profile storage was not loaded successfully.");
        return false;
    }
    if (savedWiFiProfileCount > MAX_SAVED_WIFI_PROFILES)
    {
        Serial.println("ERROR: invalid Wi-Fi profile count; refusing to write profile storage.");
        return false;
    }

    Preferences p;
    if (!p.begin(WIFI_PROFILES_NVS_NAME, false))
    {
        Serial.println("ERROR: cannot open Wi-Fi profiles NVS.");
        return false;
    }

    // Write only to the inactive bank. Invalidate it before changing its data.
    const int8_t targetBank = (activeWiFiProfileBank == 0) ? 1 : 0;
    const char bank = targetBank == 0 ? 'a' : 'b';
    const uint32_t nextGeneration = activeWiFiProfileGeneration + 1;
    char key[16];
    makeWiFiProfileKey(key, sizeof(key), bank, "valid");
    bool success = (p.putBool(key, false) > 0);

    if (success)
    {
        makeWiFiProfileKey(key, sizeof(key), bank, "gen");
        if (p.putUInt(key, nextGeneration) == 0) success = false;
        makeWiFiProfileKey(key, sizeof(key), bank, "count");
        if (success && p.putUChar(key, savedWiFiProfileCount) == 0) success = false;
    }

    for (uint8_t i = 0; success && i < savedWiFiProfileCount; ++i)
    {
        char ssidKey[16], passKey[16], dhcpKey[16];
        char ipKey[16], maskKey[16], gwKey[16], dnsKey[16];
        makeWiFiProfileKey(ssidKey, sizeof(ssidKey), bank, "ssid", i);
        makeWiFiProfileKey(passKey, sizeof(passKey), bank, "pass", i);
        makeWiFiProfileKey(dhcpKey, sizeof(dhcpKey), bank, "dhcp", i);
        makeWiFiProfileKey(ipKey, sizeof(ipKey), bank, "ip", i);
        makeWiFiProfileKey(maskKey, sizeof(maskKey), bank, "mask", i);
        makeWiFiProfileKey(gwKey, sizeof(gwKey), bank, "gw", i);
        makeWiFiProfileKey(dnsKey, sizeof(dnsKey), bank, "dns", i);

        // putString() returns strlen(value), so a successful empty string write returns 0.
        // Verify key existence and the stored value instead of treating 0 as a write failure.
        p.putString(ssidKey, savedWiFiProfiles[i].ssid);
        if (!p.isKey(ssidKey) || p.getString(ssidKey, "") != savedWiFiProfiles[i].ssid) success = false;
        p.putString(passKey, savedWiFiProfiles[i].password);
        if (!p.isKey(passKey) || p.getString(passKey, "") != savedWiFiProfiles[i].password) success = false;
        if (p.putBool(dhcpKey, savedWiFiProfiles[i].dhcp) == 0) success = false;
        p.putString(ipKey, savedWiFiProfiles[i].ip);
        if (!p.isKey(ipKey) || p.getString(ipKey, "") != savedWiFiProfiles[i].ip) success = false;
        p.putString(maskKey, savedWiFiProfiles[i].subnet);
        if (!p.isKey(maskKey) || p.getString(maskKey, "") != savedWiFiProfiles[i].subnet) success = false;
        p.putString(gwKey, savedWiFiProfiles[i].gateway);
        if (!p.isKey(gwKey) || p.getString(gwKey, "") != savedWiFiProfiles[i].gateway) success = false;
        p.putString(dnsKey, savedWiFiProfiles[i].dns);
        if (!p.isKey(dnsKey) || p.getString(dnsKey, "") != savedWiFiProfiles[i].dns) success = false;
    }

    // Verify every field before setting the commit marker.
    if (success)
    {
        makeWiFiProfileKey(key, sizeof(key), bank, "gen");
        if (p.getUInt(key, 0) != nextGeneration) success = false;
        makeWiFiProfileKey(key, sizeof(key), bank, "count");
        if (p.getUChar(key, 255) != savedWiFiProfileCount) success = false;

        for (uint8_t i = 0; success && i < savedWiFiProfileCount; ++i)
        {
            char ssidKey[16], passKey[16], dhcpKey[16];
            char ipKey[16], maskKey[16], gwKey[16], dnsKey[16];
            makeWiFiProfileKey(ssidKey, sizeof(ssidKey), bank, "ssid", i);
            makeWiFiProfileKey(passKey, sizeof(passKey), bank, "pass", i);
            makeWiFiProfileKey(dhcpKey, sizeof(dhcpKey), bank, "dhcp", i);
            makeWiFiProfileKey(ipKey, sizeof(ipKey), bank, "ip", i);
            makeWiFiProfileKey(maskKey, sizeof(maskKey), bank, "mask", i);
            makeWiFiProfileKey(gwKey, sizeof(gwKey), bank, "gw", i);
            makeWiFiProfileKey(dnsKey, sizeof(dnsKey), bank, "dns", i);

            if (!p.isKey(ssidKey) || !p.isKey(passKey) || !p.isKey(dhcpKey) ||
                !p.isKey(ipKey) || !p.isKey(maskKey) || !p.isKey(gwKey) || !p.isKey(dnsKey) ||
                p.getString(ssidKey, "") != savedWiFiProfiles[i].ssid ||
                p.getString(passKey, "") != savedWiFiProfiles[i].password ||
                p.getBool(dhcpKey, !savedWiFiProfiles[i].dhcp) != savedWiFiProfiles[i].dhcp ||
                p.getString(ipKey, "") != savedWiFiProfiles[i].ip ||
                p.getString(maskKey, "") != savedWiFiProfiles[i].subnet ||
                p.getString(gwKey, "") != savedWiFiProfiles[i].gateway ||
                p.getString(dnsKey, "") != savedWiFiProfiles[i].dns)
                success = false;
        }
    }

    // This is the transaction commit point; the old bank remains untouched.
    if (success)
    {
        makeWiFiProfileKey(key, sizeof(key), bank, "valid");
        if (p.putBool(key, true) == 0 || !p.getBool(key, false))
            success = false;
    }
    p.end();

    if (!success)
    {
        Serial.println("ERROR: Wi-Fi profile bank write/verification failed; previous committed bank was preserved.");
        return false;
    }

    activeWiFiProfileBank = targetBank;
    activeWiFiProfileGeneration = nextGeneration;
    savedWiFiProfilesInitialized = true;
    return true;
}


bool removeLegacyWiFiProfileKeysAfterMigration()
{
    if (activeWiFiProfileBank < 0 || activeWiFiProfileBank > 1)
    {
        Serial.println("ERROR: legacy Wi-Fi cleanup skipped; no active A/B bank is selected.");
        return false;
    }

    Preferences p;
    if (!p.begin(WIFI_PROFILES_NVS_NAME, false))
    {
        Serial.println("ERROR: legacy Wi-Fi cleanup skipped; cannot open profile NVS.");
        return false;
    }

    SavedWiFiProfile verifiedProfiles[MAX_SAVED_WIFI_PROFILES];
    uint8_t verifiedCount = 0;
    uint32_t verifiedGeneration = 0;
    const char bank = activeWiFiProfileBank == 0 ? 'a' : 'b';
    bool verified = readWiFiProfileBank(
        p, bank, verifiedProfiles, verifiedCount, verifiedGeneration);

    if (!verified ||
        verifiedGeneration != activeWiFiProfileGeneration ||
        verifiedCount != savedWiFiProfileCount)
    {
        p.end();
        Serial.println("ERROR: legacy Wi-Fi cleanup skipped; committed A/B bank verification failed.");
        return false;
    }

    for (uint8_t i = 0; i < verifiedCount; ++i)
    {
        if (verifiedProfiles[i].ssid != savedWiFiProfiles[i].ssid ||
            verifiedProfiles[i].password != savedWiFiProfiles[i].password ||
            verifiedProfiles[i].dhcp != savedWiFiProfiles[i].dhcp ||
            verifiedProfiles[i].ip != savedWiFiProfiles[i].ip ||
            verifiedProfiles[i].subnet != savedWiFiProfiles[i].subnet ||
            verifiedProfiles[i].gateway != savedWiFiProfiles[i].gateway ||
            verifiedProfiles[i].dns != savedWiFiProfiles[i].dns)
        {
            p.end();
            Serial.println("ERROR: legacy Wi-Fi cleanup skipped; A/B bank contents differ from migrated profiles.");
            return false;
        }
    }

    const char* fixedKeys[] = {"initialized", "count"};
    bool legacyKeysPresent = false;
    for (const char* key : fixedKeys)
        if (p.isKey(key)) legacyKeysPresent = true;

    const char* prefixes[] = {"ssid", "pass", "dhcp", "ip", "mask", "gw", "dns"};
    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES && !legacyKeysPresent; ++i)
    {
        for (const char* prefix : prefixes)
        {
            char key[8];
            snprintf(key, sizeof(key), "%s%u", prefix, (unsigned)i);
            if (p.isKey(key))
            {
                legacyKeysPresent = true;
                break;
            }
        }
    }

    if (!legacyKeysPresent)
    {
        p.end();
        return true;
    }

    bool cleanupSuccess = true;
    for (const char* key : fixedKeys)
    {
        if (p.isKey(key) && !p.remove(key))
        {
            Serial.printf("ERROR: could not remove legacy Wi-Fi key '%s'.\n", key);
            cleanupSuccess = false;
        }
    }

    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
    {
        for (const char* prefix : prefixes)
        {
            char key[8];
            snprintf(key, sizeof(key), "%s%u", prefix, (unsigned)i);
            if (p.isKey(key) && !p.remove(key))
            {
                Serial.printf("ERROR: could not remove legacy Wi-Fi key '%s'.\n", key);
                cleanupSuccess = false;
            }
        }
    }

    p.end();
    if (cleanupSuccess)
        Serial.println("Legacy Wi-Fi profile keys removed after verified A/B migration.");
    else
        Serial.println("WARNING: A/B migration is valid, but some legacy Wi-Fi keys could not be removed.");
    return cleanupSuccess;
}

void loadWiFiProfiles()
{
    wifiProfilesStorageReady = false;
    activeWiFiProfileBank = -1;
    activeWiFiProfileGeneration = 0;

    Preferences p;
    if (!p.begin(WIFI_PROFILES_NVS_NAME, false))
    {
        Serial.println("ERROR: cannot open Wi-Fi profiles NVS.");
        return;
    }

    SavedWiFiProfile bankA[MAX_SAVED_WIFI_PROFILES];
    SavedWiFiProfile bankB[MAX_SAVED_WIFI_PROFILES];
    uint8_t countA = 0, countB = 0;
    uint32_t generationA = 0, generationB = 0;
    const bool bankAValid = readWiFiProfileBank(p, 'a', bankA, countA, generationA);
    const bool bankBValid = readWiFiProfileBank(p, 'b', bankB, countB, generationB);

    if (bankAValid || bankBValid)
    {
        const bool chooseA = bankAValid &&
            (!bankBValid || (int32_t)(generationA - generationB) > 0);
        if (chooseA)
        {
            for (uint8_t i = 0; i < countA; ++i) savedWiFiProfiles[i] = bankA[i];
            savedWiFiProfileCount = countA;
            activeWiFiProfileBank = 0;
            activeWiFiProfileGeneration = generationA;
        }
        else
        {
            for (uint8_t i = 0; i < countB; ++i) savedWiFiProfiles[i] = bankB[i];
            savedWiFiProfileCount = countB;
            activeWiFiProfileBank = 1;
            activeWiFiProfileGeneration = generationB;
        }
        savedWiFiProfilesInitialized = true;
        p.end();
        wifiProfilesStorageReady = true;
        removeLegacyWiFiProfileKeysAfterMigration();
        return;
    }

    // Backward compatibility: read the original unbanked profile schema.
    const bool legacyInitialized = p.getBool("initialized", false);
    uint8_t legacyCount = p.getUChar("count", 0);
    if (legacyCount > MAX_SAVED_WIFI_PROFILES)
    {
        Serial.println("ERROR: legacy Wi-Fi profile count is invalid; preserving legacy NVS data.");
        savedWiFiProfileCount = 0;
        savedWiFiProfilesInitialized = legacyInitialized;
        p.end();
        wifiProfilesStorageReady = true;
        return;
    }

    for (uint8_t i = 0; i < legacyCount; ++i)
    {
        char legacyKey[8];
        snprintf(legacyKey, sizeof(legacyKey), "ssid%u", (unsigned)i);
        savedWiFiProfiles[i].ssid = p.getString(legacyKey, "");
        snprintf(legacyKey, sizeof(legacyKey), "pass%u", (unsigned)i);
        savedWiFiProfiles[i].password = p.getString(legacyKey, "");
        snprintf(legacyKey, sizeof(legacyKey), "dhcp%u", (unsigned)i);
        savedWiFiProfiles[i].dhcp = p.getBool(legacyKey, true);
        snprintf(legacyKey, sizeof(legacyKey), "ip%u", (unsigned)i);
        savedWiFiProfiles[i].ip = p.getString(legacyKey, "192.168.1.101");
        snprintf(legacyKey, sizeof(legacyKey), "mask%u", (unsigned)i);
        savedWiFiProfiles[i].subnet = p.getString(legacyKey, "255.255.255.0");
        snprintf(legacyKey, sizeof(legacyKey), "gw%u", (unsigned)i);
        savedWiFiProfiles[i].gateway = p.getString(legacyKey, "192.168.1.1");
        snprintf(legacyKey, sizeof(legacyKey), "dns%u", (unsigned)i);
        savedWiFiProfiles[i].dns = p.getString(legacyKey, "192.168.1.1");
    }
    p.end();
    wifiProfilesStorageReady = true;
    savedWiFiProfilesInitialized = legacyInitialized;

    if (legacyInitialized)
    {
        savedWiFiProfileCount = legacyCount;
        if (!saveWiFiProfiles())
        {
            Serial.println("ERROR: legacy Wi-Fi profiles loaded, but A/B migration failed; legacy data remains available.");
        }
        else
        {
            Serial.println("Migrated legacy Wi-Fi profiles to recoverable A/B storage.");
            removeLegacyWiFiProfileKeysAfterMigration();
        }
        return;
    }

    savedWiFiProfileCount = 0;
    if (!commonConfigReadyForWrite)
    {
        Serial.println("WARNING: Wi-Fi profile migration/initialization skipped because COMMON configuration is unavailable.");
        return;
    }

    // One-time migration of the old single-network COMMON configuration.
    if (wifiSsid.length() > 0)
    {
        savedWiFiProfiles[0].ssid = wifiSsid;
        savedWiFiProfiles[0].password = wifiPassword;
        savedWiFiProfiles[0].dhcp = dhcp;
        savedWiFiProfiles[0].ip = staticIp;
        savedWiFiProfiles[0].subnet = subnetMask;
        savedWiFiProfiles[0].gateway = gateway;
        savedWiFiProfiles[0].dns = dns;
        savedWiFiProfileCount = 1;
        if (saveWiFiProfiles())
            Serial.println("Migrated legacy Wi-Fi configuration to profile 1.");
        else
            Serial.println("ERROR: legacy Wi-Fi configuration is active in RAM but migration to profile storage failed.");
    }
    else if (!saveWiFiProfiles())
    {
        Serial.println("ERROR: could not initialize empty Wi-Fi profile storage.");
    }
}

void moveWiFiProfileToFront(uint8_t index)
{
    if (index == 0 || index >= savedWiFiProfileCount) return;
    SavedWiFiProfile selected = savedWiFiProfiles[index];
    for (int i = (int)index; i > 0; --i)
        savedWiFiProfiles[i] = savedWiFiProfiles[i - 1];
    savedWiFiProfiles[0] = selected;
}

bool saveCurrentWiFiProfile(int replacementIndex)
{
    if (wifiSsid.length() == 0) return false;

    SavedWiFiProfile previousProfiles[MAX_SAVED_WIFI_PROFILES];
    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
        previousProfiles[i] = savedWiFiProfiles[i];
    uint8_t previousCount = savedWiFiProfileCount;

    int index = findWiFiProfile(wifiSsid);
    if (index < 0)
    {
        // Never evict a saved profile implicitly. When the list is full,
        // the user must explicitly choose which profile to replace.
        if (savedWiFiProfileCount >= MAX_SAVED_WIFI_PROFILES)
        {
            if (replacementIndex < 0 || replacementIndex >= savedWiFiProfileCount)
                return false;
            index = replacementIndex;
        }
        else
        {
            index = savedWiFiProfileCount++;
        }
    }

    SavedWiFiProfile& p = savedWiFiProfiles[index];
    p.ssid = wifiSsid;
    p.password = wifiPassword;
    p.dhcp = dhcp;
    p.ip = staticIp;
    p.subnet = subnetMask;
    p.gateway = gateway;
    p.dns = dns;
    moveWiFiProfileToFront((uint8_t)index);
    if (!saveWiFiProfiles())
    {
        for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
            savedWiFiProfiles[i] = previousProfiles[i];
        savedWiFiProfileCount = previousCount;

        // saveWiFiProfiles() writes only to the inactive bank and marks it
        // valid only after all fields have been verified. On failure the
        // previously committed bank remains authoritative; do not perform
        // a second write here, because that would create another transaction
        // while the first failed transaction is still being diagnosed.
        return false;
    }

    return true;
}

bool connectToSavedWiFiProfiles(bool keepAP)
{
    if (savedWiFiProfileCount == 0) return connectToSavedWiFi(keepAP);

    // Preserve the first profile as the displayed configuration if all fail.
    for (uint8_t i = 0; i < savedWiFiProfileCount; ++i)
    {
        if (i > 0)
        {
            WiFi.disconnect(false, false);
            delay(100);
        }
        SavedWiFiProfile& p = savedWiFiProfiles[i];
        if (p.ssid.length() == 0) continue;
        wifiSsid = p.ssid; wifiPassword = p.password; dhcp = p.dhcp;
        staticIp = p.ip; subnetMask = p.subnet; gateway = p.gateway; dns = p.dns;
        Serial.printf("Trying saved Wi-Fi profile %u/%u: %s\n", i + 1, savedWiFiProfileCount, wifiSsid.c_str());
        if (connectToSavedWiFi(keepAP))
        {
            // A successful live connection remains successful even if NVS
            // persistence fails. Keep the active profile in RAM and report
            // persistence errors for diagnosis.
            moveWiFiProfileToFront(i);
            if (!saveWiFiProfiles())
                Serial.println("ERROR: connected to Wi-Fi, but could not persist the updated profile order.");

            commonConfigured = true;
            if (!saveCommonConfig())
                Serial.println("ERROR: connected to Wi-Fi, but could not persist COMMON network configuration.");

            return true;
        }
    }
    if (savedWiFiProfileCount > 0)
    {
        SavedWiFiProfile& p = savedWiFiProfiles[0];
        wifiSsid = p.ssid; wifiPassword = p.password; dhcp = p.dhcp;
        staticIp = p.ip; subnetMask = p.subnet; gateway = p.gateway; dns = p.dns;
    }
    return false;
}

bool clearWiFiProfiles()
{
    Preferences p;
    if (!p.begin(WIFI_PROFILES_NVS_NAME, false))
    {
        Serial.println("ERROR: cannot open Wi-Fi profiles NVS for clearing.");
        return false;
    }

    bool success = p.clear();
    p.end();

    if (!success)
    {
        Serial.println("ERROR: failed to clear Wi-Fi profiles NVS.");
        return false;
    }

    savedWiFiProfileCount = 0;
    savedWiFiProfilesInitialized = false;
    activeWiFiProfileBank = -1;
    activeWiFiProfileGeneration = 0;
    wifiProfilesStorageReady = true;
    return true;
}

void handleWiFiProfileEdit()
{
    if (!requireServiceAuth()) return;
    if (!wifiProfilesStorageReady)
    {
        server.send(503, "text/plain; charset=UTF-8", "Хранилище Wi-Fi-профилей временно недоступно.");
        return;
    }
    int index = server.hasArg("index") ? server.arg("index").toInt() : -1;
    if (index < 0 || index >= savedWiFiProfileCount)
    {
        server.send(400, "text/plain; charset=UTF-8", "Invalid Wi-Fi profile index.");
        return;
    }
    SavedWiFiProfile& p = savedWiFiProfiles[index];
    wifiSsid = p.ssid; wifiPassword = p.password; dhcp = p.dhcp;
    staticIp = p.ip; subnetMask = p.subnet; gateway = p.gateway; dns = p.dns;
    server.sendHeader("Location", "/network", true);
    server.send(303, "text/plain", "");
}

void handleWiFiProfileDelete()
{
    if (!requireServiceAuth()) return;
    if (!wifiProfilesStorageReady)
    {
        server.send(503, "text/plain; charset=UTF-8", "Хранилище Wi-Fi-профилей временно недоступно. Удаление отменено.");
        return;
    }
    int index = server.hasArg("index") ? server.arg("index").toInt() : -1;
    if (index < 0 || index >= savedWiFiProfileCount)
    {
        server.send(400, "text/plain; charset=UTF-8", "Invalid Wi-Fi profile index.");
        return;
    }

    SavedWiFiProfile previousProfiles[MAX_SAVED_WIFI_PROFILES];
    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
        previousProfiles[i] = savedWiFiProfiles[i];
    uint8_t previousCount = savedWiFiProfileCount;

    String oldWifiSsid = wifiSsid;
    String oldWifiPassword = wifiPassword;
    bool oldDhcp = dhcp;
    String oldStaticIp = staticIp;
    String oldSubnetMask = subnetMask;
    String oldGateway = gateway;
    String oldDns = dns;
    bool oldCommonConfigured = commonConfigured;

    bool wasCurrentProfile = (wifiSsid == savedWiFiProfiles[index].ssid);
    for (uint8_t i = (uint8_t)index; i + 1 < savedWiFiProfileCount; ++i)
        savedWiFiProfiles[i] = savedWiFiProfiles[i + 1];
    --savedWiFiProfileCount;

    if (!saveWiFiProfiles())
    {
        for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
            savedWiFiProfiles[i] = previousProfiles[i];
        savedWiFiProfileCount = previousCount;
        if (!saveWiFiProfiles())
            Serial.println("ERROR: could not restore Wi-Fi profiles after delete failure.");
        server.send(500, "text/plain; charset=UTF-8", "Не удалось удалить Wi-Fi-профиль из NVS.");
        return;
    }

    if (wasCurrentProfile)
    {
        if (savedWiFiProfileCount == 0)
        {
            // Prevent legacy single-network fields from resurrecting a deleted profile.
            wifiSsid = "";
            wifiPassword = "";
            commonConfigured = false;
        }
        else
        {
            wifiSsid = savedWiFiProfiles[0].ssid;
            wifiPassword = savedWiFiProfiles[0].password;
            dhcp = savedWiFiProfiles[0].dhcp;
            staticIp = savedWiFiProfiles[0].ip;
            subnetMask = savedWiFiProfiles[0].subnet;
            gateway = savedWiFiProfiles[0].gateway;
            dns = savedWiFiProfiles[0].dns;
        }

        if (!saveCommonConfig())
        {
            wifiSsid = oldWifiSsid;
            wifiPassword = oldWifiPassword;
            dhcp = oldDhcp;
            staticIp = oldStaticIp;
            subnetMask = oldSubnetMask;
            gateway = oldGateway;
            dns = oldDns;
            commonConfigured = oldCommonConfigured;

            for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
                savedWiFiProfiles[i] = previousProfiles[i];
            savedWiFiProfileCount = previousCount;

            if (!saveWiFiProfiles())
                Serial.println("ERROR: could not restore Wi-Fi profiles after COMMON config save failure.");
            if (!saveCommonConfig())
                Serial.println("ERROR: could not restore COMMON config after profile delete failure.");

            server.send(500, "text/plain; charset=UTF-8", "Не удалось сохранить обновлённую сетевую конфигурацию. Удаление отменено.");
            return;
        }
    }

    server.sendHeader("Location", "/network", true);
    server.send(303, "text/plain", "");
}


void createDeviceIdIfNeeded();

// Network
bool connectToSavedWiFi(bool keepAP = false);
void startSetupAP();
void startRecoveryAP();

// Wi-Fi scan
int scanWiFiNetworks();
String wifiStatusName(wl_status_t status);
String wifiEncryptionName(wifi_auth_mode_t encryption);

// Web
void registerWebServerRoutes();
void startWebServer();

void handleRoot();
void handleLanguageSave();
void handleCommonStatus();
void handleNetwork();
void handleNetworkNew();
void handleWiFiProfilesPage();
void handleWiFiProfileEditPage();
void handleWiFiProfileUpdate();
void handleWiFiProfileSelectPage();
void handleWiFiProfileConnect();
void handleNetworkScan();
void handleNetworkSave();
void handleNetworkSaveCancel();
void handleWiFiProfileEdit();
void handleWiFiProfileDelete();
void handleSecuritySave();

void handleDevice();
void handleDeviceSave();

void handleApplication();
void handleApplicationWebAction();

void handleSecurity()
{
    if (!requireWebAuth()) return;
    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "ct.page.title.security");
    html += "<p><a href='/'>";
    htmlWriteLocalized(html, "ct.security.back");
    html += "</a></p><h1>";
    htmlWriteLocalized(html, "ct.security.title");
    html += "</h1><p>";
    htmlWriteLocalized(html, "ct.security.intro");
    html += "</p><form action='/security-save' method='POST'><input type='hidden' name='type' value='web'><label>";
    htmlWriteLocalized(html, "ct.security.admin_new");
    html += "</label><input type='password' name='newPassword' minlength='4' required><label>";
    htmlWriteLocalized(html, "ct.security.admin_confirm");
    html += "</label><input type='password' name='confirmPassword' minlength='4' required><button type='submit'>";
    htmlWriteLocalized(html, "ct.security.admin_change");
    html += "</button></form><form action='/security-save' method='POST' class='security-service-form'><input type='hidden' name='type' value='service'><label>";
    htmlWriteLocalized(html, "ct.security.service_current");
    html += "</label><input type='password' name='currentPassword' required><label>";
    htmlWriteLocalized(html, "ct.security.service_new");
    html += "</label><input type='password' name='newPassword' minlength='4' required><label>";
    htmlWriteLocalized(html, "ct.security.service_confirm");
    html += "</label><input type='password' name='confirmPassword' minlength='4' required><button type='submit'>";
    htmlWriteLocalized(html, "ct.security.service_change");
    html += "</button></form>";
    htmlFooterStream(html);
    html.finish();
}

void handleCommonConnections()
{
    if (!requireWebAuth()) return;
    const CommonConnectionSettings* settings = commonGetConnectionSettings();
    if (settings == nullptr) {
        server.send(500, "text/plain; charset=UTF-8", "Connection settings unavailable.");
        return;
    }
    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "ct.page.title.peripheral_connections");
    html += "<main><h1 class='network-page-title'>";
    htmlWriteLocalized(html, "ct.connections.title");
    html += "</h1><p class='page-intro'>";
    htmlWriteLocalized(html, "ct.connections.intro");
    html += "</p><form action='/connections-save' method='POST'><h2 class='network-subheading'>";
    htmlWriteLocalized(html, "ct.connections.scale_uart");
    html += "</h2><label for='uartBaud'>";
    htmlWriteLocalized(html, "ct.connections.baud");
    html += " (baud)</label><input id='uartBaud' name='uartBaud' type='number' min='300' max='115200' step='1' required value='";
    html += static_cast<unsigned long>(settings->uartBaud);
    html += "'><div class='status-info-grid'><div><label for='uartRxPin'>UART RX — GPIO ESP32</label><input id='uartRxPin' name='uartRxPin' type='number' min='0' max='21' step='1' required value='";
    html += static_cast<unsigned long>(settings->uartRxPin);
    html += "'></div><div><label for='uartTxPin'>UART TX — GPIO ESP32</label><input id='uartTxPin' name='uartTxPin' type='number' min='0' max='21' step='1' required value='";
    html += static_cast<unsigned long>(settings->uartTxPin);
    html += "'></div></div><p class='page-intro'>UART: 8N1. Connect RX to converter TX and TX to converter RX. Restart the controller after changing pins or baud rate.</p><h2 class='network-subheading'>";
    htmlWriteLocalized(html, "ct.connections.printer");
    html += "</h2><label for='printerIp'>";
    htmlWriteLocalized(html, "ct.connections.printer_ip");
    html += "</label><input id='printerIp' name='printerIp' type='text' maxlength='15' required value='";
    html += settings->printerAddress.toString();
    html += "'><label for='printerPort'>";
    htmlWriteLocalized(html, "ct.connections.tcp_port");
    html += "</label><input id='printerPort' name='printerPort' type='number' min='1' max='65535' step='1' required value='";
    html += static_cast<unsigned long>(settings->printerPort);
    html += "'><div class='form-actions'><button type='submit'>";
    htmlWriteLocalized(html, "ct.connections.save");
    html += "</button><a class='button' href='/maintenance'>";
    htmlWriteLocalized(html, "ct.connections.back");
    html += "</a></div></form></main>";
    htmlFooterStream(html);
    html.finish();
}

void handleCommonConnectionsSave();
void handleOTA()
{
    if (!requireWebAuth()) return;
    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "ct.page.title.firmware_update");
    html += "<h1>";
    htmlWriteLocalized(html, "ct.ota.title");
    html += "</h1><div class='info'><b>";
    htmlWriteLocalized(html, "ct.ota.current_version");
    html += "</b> ";
    html += FIRMWARE_VERSION;
    html += "<br><b>IP:</b> ";
    if (WiFi.status() == WL_CONNECTED) html += WiFi.localIP();
    else htmlWriteLocalized(html, "ct.ota.no_connection");
    html += "</div><div class='info'>";
    htmlWriteLocalized(html, "ct.ota.upload_instructions");
    html += "</div><form id='otaForm' method='POST' action='/ota-upload' enctype='multipart/form-data'>";
    html += "<div class='ota-file-picker'><label class='button' for='otaFile'>";
    htmlWriteLocalized(html, "ct.ota.choose_file");
    html += "</label><span id='otaFileName'>";
    htmlWriteLocalized(html, "ct.ota.no_file");
    html += "</span><input class='ota-file-native' type='file' id='otaFile' name='firmware' accept='.bin' required></div><br><br><button type='submit' id='otaButton'>";
    htmlWriteLocalized(html, "ct.ota.upload");
    html += "</button></form><div id='otaStatus' class='info ota-status'>";
    htmlWriteLocalized(html, "ct.ota.preparing");
    html += "</div><progress id='otaProgress' class='ota-progress' value='0' max='100'></progress>";
    htmlFooterStream(html);
    html.finish();
}

// ============================================================
// COMMON — OTA UPLOAD HANDLER
// ============================================================

void handleOTAUploadData()
{
    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START)
    {
        if (!requireWebAuth())
        {
            otaUploadError = true;
            otaErrorMessage = "Требуется авторизация Web.";
            return;
        }

        otaUploadStarted = false;
        otaUploadSuccess = false;
        otaUploadError = false;
        otaRestartPending = false;
        otaRestartAt = 0;
        otaErrorMessage = "";

        Serial.println();
        Serial.println("========================================");
        Serial.println("OTA UPDATE START");
        Serial.println("========================================");
        Serial.print("File: ");
        Serial.println(upload.filename);

        const size_t filenameLength = upload.filename.length();
        bool isBinFile = filenameLength >= 4;

        if (isBinFile)
        {
            const char* filename = upload.filename.c_str();
            const size_t extensionStart = filenameLength - 4;
            isBinFile =
                filename[extensionStart] == '.' &&
                (filename[extensionStart + 1] | 0x20) == 'b' &&
                (filename[extensionStart + 2] | 0x20) == 'i' &&
                (filename[extensionStart + 3] | 0x20) == 'n';
        }

        if (!isBinFile)
        {
            otaUploadError = true;
            otaErrorMessage =
                "Неверный файл. Требуется файл .bin.";

            Serial.println(otaErrorMessage);
            return;
        }

        size_t updateSize = UPDATE_SIZE_UNKNOWN;

        if (server.hasArg("size"))
        {
            updateSize =
                (size_t)server.arg("size").toInt();
        }

        Serial.print("Update size: ");
        Serial.println((unsigned long)updateSize);

        if (!Update.begin(updateSize, U_FLASH))
        {
            otaUploadError = true;
            otaErrorMessage = "Не удалось начать OTA: ";
            otaErrorMessage += Update.errorString();

            Serial.println(otaErrorMessage);
            Update.printError(Serial);
            return;
        }

        otaUploadStarted = true;
    }
    else if (upload.status == UPLOAD_FILE_WRITE)
    {
        if (!otaUploadStarted || otaUploadError)
        {
            return;
        }

        size_t written =
            Update.write(
                upload.buf,
                upload.currentSize
            );

        if (written != upload.currentSize)
        {
            otaUploadError = true;
            otaErrorMessage = "Ошибка записи OTA: ";
            otaErrorMessage += Update.errorString();

            Serial.println(otaErrorMessage);
            Update.printError(Serial);
        }
    }
    else if (upload.status == UPLOAD_FILE_ABORTED)
    {
        otaUploadError = true;
        otaErrorMessage =
            "Загрузка OTA прервана.";

        Serial.println(otaErrorMessage);

        if (otaUploadStarted)
        {
            Update.end(false);
        }
    }
    else if (upload.status == UPLOAD_FILE_END)
    {
        if (!otaUploadStarted || otaUploadError)
        {
            return;
        }

        if (Update.end(true))
        {
            otaUploadSuccess = true;

            Serial.print("OTA update successful. Bytes: ");
            Serial.println((unsigned long)upload.totalSize);
            Serial.println("Controller will restart.");
        }
        else
        {
            otaUploadError = true;
            otaErrorMessage = "OTA verification/finalization failed: ";
            otaErrorMessage += Update.errorString();

            Serial.println(otaErrorMessage);
            Update.printError(Serial);
        }
    }
}


void handleOTAUpload()
{
    if (!requireWebAuth()) return;

    server.sendHeader(
        "Connection",
        "close"
    );

    if (otaUploadSuccess && !otaUploadError)
    {
        beginHtmlStreamResponse();

        HtmlStreamWriter html;
        html += "<h2>OTA обновление успешно завершено.</h2>";
        html += "<p>Контроллер перезапускается.</p>";
        html.finish();

        // Перезапуск выполняется после завершения текущего HTTP-обработчика.
        // Это позволяет браузеру получить ответ OTA до перезагрузки ESP32.
        otaRestartPending = true;
        otaRestartAt = millis() + 1000;
        return;
    }

    beginHtmlStreamResponse(500);

    HtmlStreamWriter html;
    html += "<h2>Ошибка OTA</h2><p>";
    if (otaErrorMessage.length() > 0)
        html.writeEscaped(otaErrorMessage);
    else
        html += "OTA обновление не выполнено.";
    html += "</p><p><a href='/ota'>Вернуться к обновлению</a></p>";
    html.finish();
}


// ============================================================
// COMMON — RESET SETTINGS
// ============================================================

void handleResetSettings()
{
    if (!requireServiceAuth()) return;
    if (!resetCommonConfig())
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "Reset Settings не завершён: не удалось очистить или сохранить COMMON NVS. Перезапуск отменён.");
        return;
    }

    if (!appResetConfig())
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "COMMON settings were reset, but APPLICATION storage could not be cleared. Restart cancelled.");
        return;
    }

    beginHtmlStreamResponse();
    HtmlStreamWriter html;
    htmlHeaderStream(html, "ct.page.title.reset_settings");
    html += "<h1>Настройки сброшены</h1>";
    html += "<p>Контроллер будет перезапущен и перейдет в режим первоначальной настройки.</p>";
    html += "<p>После перезапуска подключитесь к Wi-Fi сети контроллера и откройте:</p>";
    html += "<p><a href='http://192.168.4.1/'>http://192.168.4.1/</a></p>";
    html += "<p>Страница текущего подключения после сброса недоступна, поскольку сетевые настройки удаляются.</p>";
    htmlFooterStream(html);
        html.finish();

    configResetRestartPending = true;
    configResetRestartAt = millis() + 1000;
}

// COMMON — FACTORY RESET
// ============================================================

void handleFactoryReset()
{
    if (!requireServiceAuth()) return;

    String savedDeviceId = deviceId;
    String savedSerial = serialNumber;

    // Remove saved Wi-Fi profiles first. Do not continue with the factory
    // reset if the profile namespace could not be cleared.
    if (!clearWiFiProfiles())
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "Factory Reset не выполнен: не удалось очистить сохранённые Wi-Fi профили. Остальные настройки не сброшены.");
        return;
    }

    if (!appNVS.begin(APP_NVS_NAME, false))
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "Factory Reset частично выполнен: Wi-Fi профили очищены, но не удалось открыть NVS приложения. COMMON и приложение не сброшены.");
        return;
    }

    bool appCleared = appNVS.clear();
    appNVS.end();
    if (!appCleared)
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "Factory Reset частично выполнен: Wi-Fi профили очищены, но не удалось очистить NVS приложения. COMMON и приложение не сброшены.");
        return;
    }

    if (!appFactoryReset())
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "APPLICATION reset failed after its NVS namespace was cleared. COMMON reset was not continued.");
        return;
    }

    if (!resetCommonConfig())
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "Factory Reset выполнен частично: Wi-Fi профили и NVS приложения очищены, но COMMON NVS не удалось полностью сбросить и сохранить. Перезапуск отменён.");
        return;
    }

    deviceId = savedDeviceId;
    serialNumber = savedSerial;

    beginHtmlStreamResponse();
    HtmlStreamWriter html;
    htmlHeaderStream(html, "ct.page.title.factory_reset");
    html += "<h1>Factory Reset выполнен</h1>";
    html += "<p>Контроллер будет перезапущен и перейдет в режим первоначальной настройки.</p>";
    html += "<p>После перезапуска подключитесь к Wi-Fi сети контроллера и откройте:</p>";
    html += "<p><a href='http://192.168.4.1/'>http://192.168.4.1/</a></p>";
    html += "<p>Страница текущего подключения после сброса недоступна, поскольку сетевые настройки удаляются.</p>";
    htmlFooterStream(html);
        html.finish();

    configResetRestartPending = true;
    configResetRestartAt = millis() + 1000;
}

// COMMON — RESTART
// ============================================================

void handleRestart()
{
    if (!requireWebAuth()) return;

    beginHtmlStreamResponse();
    HtmlStreamWriter html;
    htmlHeaderStream(html, "ct.page.title.restart");
    html += "<h1>Перезапуск</h1>";
    html += "<p>Контроллер перезапускается.</p>";
    html += "<p>Страница автоматически обновится после восстановления контроллера.</p>";
    html += "<div id='commonRestartPage'></div>";
    htmlFooterStream(html);
        html.finish();

    delay(500);
    ESP.restart();
}

// COMMON — WIFI EVENTS AND WEB SERVER RECOVERY
// ============================================================

void commonWiFiEventHandler(WiFiEvent_t event, WiFiEventInfo_t info)
{
    // Event context only records state. Wi-Fi and WebServer APIs run in loop().
    if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP)
    {
        if (commonWifiDisconnectedAfterIP)
        {
            commonWifiRecoveryPending = true;
            commonWifiDisconnectedAfterIP = false;
        }
        commonWifiHadIP = true;
    }
    else if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED && commonWifiHadIP)
    {
        commonWifiDisconnectedAfterIP = true;
        commonWifiLastDisconnectReason = info.wifi_sta_disconnected.reason;
        commonWifiHadIP = false;
    }
}

void commonFinishWiFiRecovery()
{
    const bool wasRecoveryAP = currentMode == "RECOVERY";

    if (wasRecoveryAP)
    {
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_STA);
        currentMode = "NORMAL";
    }

    commonWifiRecoveryState = CommonWiFiRecoveryState::IDLE;
    commonWifiRecoveryProfileIndex = 0;
    commonWifiHadIP = true;
    commonWifiDisconnectedAfterIP = false;
    commonWifiRecoveryPending = false;

    Serial.println("COMMON WIFI RECOVERY: station connection restored.");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("RSSI: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");

    if (commonWebServerStarted)
    {
        server.close();
        delay(20);
        server.begin();
        commonWebRecoveryCount++;
        Serial.print("COMMON WIFI RECOVERY: HTTP listener restarted, count=");
        Serial.println(commonWebRecoveryCount);
    }
}

void commonStartWiFiRecoveryAttempt()
{
    const uint8_t profileCount = savedWiFiProfileCount;
    const bool useLegacyConfig = profileCount == 0;

    if (useLegacyConfig && wifiSsid.length() == 0)
    {
        if (currentMode != "RECOVERY")
            startRecoveryAP();
        else
        {
            commonWifiRecoveryState = CommonWiFiRecoveryState::RECOVERY_WAIT;
            commonWifiRecoveryNextAttemptAt = millis() + COMMON_WIFI_RECOVERY_RETRY_INTERVAL_MS;
        }
        return;
    }

    if (!useLegacyConfig && commonWifiRecoveryProfileIndex >= profileCount)
    {
        if (currentMode != "RECOVERY")
            startRecoveryAP();
        else
        {
            commonWifiRecoveryState = CommonWiFiRecoveryState::RECOVERY_WAIT;
            commonWifiRecoveryProfileIndex = 0;
            commonWifiRecoveryNextAttemptAt = millis() + COMMON_WIFI_RECOVERY_RETRY_INTERVAL_MS;
        }
        return;
    }

    if (!useLegacyConfig)
    {
        const SavedWiFiProfile& profile = savedWiFiProfiles[commonWifiRecoveryProfileIndex];
        ++commonWifiRecoveryProfileIndex;

        if (profile.ssid.length() == 0)
        {
            commonWifiRecoveryState = CommonWiFiRecoveryState::WAITING;
            commonWifiRecoveryNextAttemptAt = millis() + COMMON_WIFI_PROFILE_RETRY_DELAY_MS;
            return;
        }

        wifiSsid = profile.ssid;
        wifiPassword = profile.password;
        dhcp = profile.dhcp;
        staticIp = profile.ip;
        subnetMask = profile.subnet;
        gateway = profile.gateway;
        dns = profile.dns;
    }
    else
    {
        // The legacy single-profile configuration remains a supported fallback.
        commonWifiRecoveryProfileIndex = 1;
    }

    const bool keepRecoveryAP = currentMode == "RECOVERY";
    WiFi.mode(keepRecoveryAP ? WIFI_AP_STA : WIFI_STA);
    WiFi.disconnect(false, false);

    bool configAccepted = false;
    if (dhcp)
    {
        configAccepted = WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
    }
    else
    {
        IPAddress ip, mask, gw, dnsAddress;
        if (ip.fromString(staticIp) && mask.fromString(subnetMask)
            && gw.fromString(gateway) && dnsAddress.fromString(dns))
        {
            configAccepted = WiFi.config(ip, gw, mask, dnsAddress);
        }
    }

    if (!configAccepted)
    {
        commonWifiRecoveryState = CommonWiFiRecoveryState::WAITING;
        commonWifiRecoveryNextAttemptAt = millis() + COMMON_WIFI_PROFILE_RETRY_DELAY_MS;
        return;
    }

    Serial.print("COMMON WIFI RECOVERY: trying saved profile ");
    Serial.print(useLegacyConfig ? 1 : commonWifiRecoveryProfileIndex);
    Serial.print("/");
    Serial.print(useLegacyConfig ? 1 : profileCount);
    Serial.print(": ");
    Serial.println(wifiSsid);

    WiFi.begin(wifiSsid.c_str(), wifiPassword.c_str());
    commonWifiRecoveryStartedAt = millis();
    commonWifiRecoveryState = CommonWiFiRecoveryState::CONNECTING;
}

void commonProcessWiFiRecovery()
{
    const uint32_t now = millis();

    // A successful connection is checked only while a recovery attempt is active.
    if (commonWifiRecoveryState == CommonWiFiRecoveryState::CONNECTING
        && WiFi.status() == WL_CONNECTED
        && WiFi.localIP() != IPAddress(0, 0, 0, 0))
    {
        commonFinishWiFiRecovery();
        return;
    }

    if (commonWifiRecoveryPending)
    {
        commonWifiRecoveryPending = false;
        if (WiFi.status() == WL_CONNECTED)
        {
            // A normal station auto-reconnect may complete without our own attempt.
            if (commonWifiRecoveryState == CommonWiFiRecoveryState::IDLE)
            {
                Serial.println("COMMON WIFI RECOVERY: station reconnected automatically.");
                if (commonWebServerStarted)
                {
                    server.close();
                    delay(20);
                    server.begin();
                }
            }
            commonWifiHadIP = true;
            commonWifiDisconnectedAfterIP = false;
            commonWifiRecoveryState = CommonWiFiRecoveryState::IDLE;
            return;
        }
    }

    if (commonWifiDisconnectedAfterIP)
    {
        commonWifiDisconnectedAfterIP = false;
        if (commonWifiRecoveryState == CommonWiFiRecoveryState::IDLE)
        {
            Serial.print("COMMON WIFI: station disconnected; reason=");
            Serial.println((unsigned int)commonWifiLastDisconnectReason);
            commonWifiRecoveryState = CommonWiFiRecoveryState::WAITING;
            commonWifiRecoveryProfileIndex = 0;
            commonWifiRecoveryNextAttemptAt = now + COMMON_WIFI_RECONNECT_DELAY_MS;
        }
    }

    if (commonWifiRecoveryState == CommonWiFiRecoveryState::CONNECTING)
    {
        if ((uint32_t)(now - commonWifiRecoveryStartedAt) >= COMMON_WIFI_PROFILE_TIMEOUT_MS)
        {
            WiFi.disconnect(false, false);
            commonWifiRecoveryState = CommonWiFiRecoveryState::WAITING;
            commonWifiRecoveryNextAttemptAt = now + COMMON_WIFI_PROFILE_RETRY_DELAY_MS;
        }
        return;
    }

    if ((commonWifiRecoveryState == CommonWiFiRecoveryState::WAITING
        || commonWifiRecoveryState == CommonWiFiRecoveryState::RECOVERY_WAIT)
        && (int32_t)(now - commonWifiRecoveryNextAttemptAt) >= 0)
    {
        if (commonWifiRecoveryState == CommonWiFiRecoveryState::RECOVERY_WAIT)
            commonWifiRecoveryProfileIndex = 0;
        commonStartWiFiRecoveryAttempt();
    }
}


// ============================================================
// COMMON — START WEB SERVER
// ============================================================

#include "ct_app_web_routes_impl.h"

void registerWebServerRoutes()
{
    if (commonWebRoutesRegistered)
    {
        return;
    }

    const char* headerKeys[] = {"Cookie"};
    server.collectHeaders(headerKeys, 1);

    server.on(
        "/login",
        HTTP_ANY,
        handleLogin
    );

    server.on(
        "/common.css",
        HTTP_GET,
        handleCommonCss
    );

    server.on(
        "/common-localization.js",
        HTTP_GET,
        handleCommonLocalizationScript
    );

    server.on(
        "/common-ui.js",
        HTTP_GET,
        handleCommonUiScript
    );

    server.on(
        "/common/heap",
        HTTP_GET,
        handleCommonHeap
    );

    server.on(
        "/",
        HTTP_GET,
        handleRoot
    );

    server.on(
        "/language-save",
        HTTP_POST,
        handleLanguageSave
    );

    server.on(
        "/status",
        HTTP_GET,
        handleCommonStatus
    );

    server.on(
        "/network",
        HTTP_GET,
        handleNetwork
    );

    server.on("/profiles", HTTP_GET, handleWiFiProfilesPage);
    server.on("/profile-edit-page", HTTP_GET, handleWiFiProfileEditPage);
    server.on("/profile-update", HTTP_POST, handleWiFiProfileUpdate);
    server.on("/network-select-profile", HTTP_GET, handleWiFiProfileSelectPage);
    server.on("/network-connect-profile", HTTP_POST, handleWiFiProfileConnect);
    server.on("/network-new", HTTP_GET, handleNetworkNew);

    server.on(
        "/network-scan",
        HTTP_GET,
        handleNetworkScan
    );

    server.on(
        "/network-save",
        HTTP_POST,
        handleNetworkSave
    );

    server.on("/network-save-cancel", HTTP_GET, handleNetworkSaveCancel);

    server.on("/profile-edit", HTTP_POST, handleWiFiProfileEdit);
    server.on("/profile-delete", HTTP_POST, handleWiFiProfileDelete);

    server.on(
        "/device",
        HTTP_GET,
        handleDevice
    );

    server.on(
        "/device-save",
        HTTP_POST,
        handleDeviceSave
    );

    server.on(
        "/application",
        HTTP_GET,
        handleApplication
    );

    server.on(
        "/application/action",
        HTTP_POST,
        handleApplicationWebAction
    );

    server.on(
        "/application/action-status",
        HTTP_GET,
        handleApplicationWebActionStatus
    );

    // APPLICATION routes are registered statically through CT-owned protected helpers.
    appRegisterWebRoutes();

    server.on("/connections", HTTP_GET, handleCommonConnections);
    server.on("/connections-save", HTTP_POST, handleCommonConnectionsSave);

    server.on("/security", HTTP_GET, handleSecurity);
    server.on("/maintenance", HTTP_GET, handleMaintenance);

    server.on(
        "/security-save",
        HTTP_POST,
        handleSecuritySave
    );

    server.on(
        "/ota",
        HTTP_GET,
        handleOTA
    );

    server.on(
        "/ota-upload",
        HTTP_POST,
        handleOTAUpload,
        handleOTAUploadData
    );

    server.on(
        "/reset-settings",
        HTTP_POST,
        handleResetSettings
    );

    server.on(
        "/factory-reset",
        HTTP_POST,
        handleFactoryReset
    );

    server.on(
        "/restart",
        HTTP_GET,
        handleRestart
    );

    server.onNotFound(
        []()
        {
            server.send(
                404,
                "text/plain; charset=UTF-8",
                "404 - Not Found"
            );
        }
    );

    commonWebRoutesRegistered = true;

    Serial.println("Web Server routes registered.");
}

void startWebServer()
{
    if (commonWebServerStarted)
    {
        return;
    }

    if (!commonWebRoutesRegistered)
    {
        registerWebServerRoutes();
    }

    // WebServer is started only after COMMON networking and APPLICATION
    // initialization have completed. Routes are registered exactly once.
    server.begin();
    commonWebServerStarted = true;

    Serial.println("Web Server started.");
}


// ============================================================
// COMMON — API FOR APPLICATION
// ============================================================

const String& commonGetDeviceId()
{
    return deviceId;
}


const String& commonGetSerialNumber()
{
    return serialNumber;
}


const String& commonGetDeviceName()
{
    return deviceName;
}


const String& commonGetLanguage()
{
    return uiLanguage;
}


bool commonWiFiConnected()
{
    return (
        WiFi.status() ==
        WL_CONNECTED
    );
}


IPAddress commonGetIPAddress()
{
    if (
        WiFi.status() ==
        WL_CONNECTED
    )
    {
        return WiFi.localIP();
    }

    if (
        currentMode == "SETUP" ||
        currentMode == "RECOVERY"
    )
    {
        return WiFi.softAPIP();
    }

    return IPAddress(
        0,
        0,
        0,
        0
    );
}


// Selected APPLICATION implementation. CI stages either the CT stub
// or one concrete application binding at this include point.
#include "ct_application_binding.h"

#ifndef CT_HAS_APPLICATION
#define CT_HAS_APPLICATION 1
#endif

// COMMON-owned asynchronous Wi-Fi provisioning and scan manager.
#include "ct_wifi_provisioning_manager.h"

#ifndef CT_ENABLE_BLE
#define CT_ENABLE_BLE 0
#endif

#if CT_ENABLE_BLE
#include "ct_ble_provisioning_server.h"
#endif
void setup()
{
    Serial.begin(
        115200
    );

    delay(500);

    // Register Wi-Fi event monitoring before attempting any saved profile.
    WiFi.onEvent(commonWiFiEventHandler);

    Serial.println();
    Serial.println();

    Serial.println(
        "========================================"
    );

    Serial.println(
        "ESP32 CONTROLLER PLATFORM"
    );

    Serial.print(
        "CT v"
    );

    Serial.println(
        FIRMWARE_VERSION
    );

    Serial.println(
        "========================================"
    );

    // --------------------------------------------------------
    // Load COMMON configuration
    // --------------------------------------------------------

    loadCommonConfig();
    loadWiFiProfiles();

    // --------------------------------------------------------
    // Create Device ID
    // --------------------------------------------------------

    createDeviceIdIfNeeded();

    webSessionToken = makeAuthToken();

    Serial.println("Web session token initialized.");

    // --------------------------------------------------------
    // Show configuration
    // --------------------------------------------------------

    Serial.println();
    Serial.println(
        "COMMON CONFIGURATION"
    );

    Serial.println(
        "----------------------------------------"
    );

    Serial.print(
        "Device ID: "
    );

    Serial.println(
        deviceId
    );

    Serial.print(
        "Serial Number: "
    );

    if (
        serialNumber.length() > 0
    )
    {
        Serial.println(
            serialNumber
        );
    }
    else
    {
        Serial.println(
            "(not set)"
        );
    }

    Serial.print(
        "Device Name: "
    );

    Serial.println(
        deviceName
    );

    Serial.print(
        "Controller Type: "
    );

    Serial.println(
        controllerType
    );

    Serial.print(
        "Configured: "
    );

    Serial.println(
        commonConfigured
        ? "YES"
        : "NO"
    );

    // --------------------------------------------------------
    // APPLICATION configuration
    // --------------------------------------------------------

#if CT_HAS_APPLICATION
    appLoadConfig();
#else
    applicationLifecycleState = ApplicationLifecycleState::NOT_SELECTED;
    applicationStateChangedAtMs = millis();
#endif

    // --------------------------------------------------------
    // Network
    // --------------------------------------------------------

    bool wifiConnected =
        false;

    if (
        commonConfigured || savedWiFiProfileCount > 0
    )
    {
        wifiConnected =
            connectToSavedWiFiProfiles();

        if (!wifiConnected)
        {
            startRecoveryAP();
        }
    }
    else
    {
        startSetupAP();
    }

        // --------------------------------------------------------
    // Register Web Server routes once. Actual server start is deferred
    // until APPLICATION and COMMON transport initialization are complete.
    // --------------------------------------------------------

    registerWebServerRoutes();

    // COMMON network initialization is complete.
    commonLifecycleState = CommonLifecycleState::NETWORK_READY;
    startWebServer();
    commonLifecycleState = CommonLifecycleState::WEB_READY;

    // Start the APPLICATION worker only when a concrete binding is linked.
#if CT_HAS_APPLICATION
    applicationRuntimeStart();
#else
    Serial.println("APPLICATION runtime not started: no APPLICATION selected.");
#endif

#if CT_ENABLE_BLE
    // BLE GATT is a COMMON provisioning transport, available only in Setup/Recovery.
    commonBleProvisioningSetup();
#endif

    Serial.println();
    Serial.println(
        "========================================"
    );

    Serial.println(
        "COMMON initialization complete."
    );

    Serial.println(
        "========================================"
    );
}


// ============================================================
// LOOP
// ============================================================

void loop()
{
    // COMMON

    commonProcessWiFiRecovery();
    commonWiFiProvisioningLoop();
#if CT_ENABLE_BLE
    commonBleProvisioningLoop();
#endif
#if CT_HAS_APPLICATION
    commonProcessApplicationLifecycleReports();
    commonMonitorApplicationTaskExit();
    commonMonitorApplicationHeartbeat();
#endif

#if CT_RUNTIME_TEST_CONSOLE
    commonProcessApplicationRuntimeTestConsole();
#endif

    if (commonWebServerStarted)
    {
        server.handleClient();
    }

    if (otaRestartPending && (long)(millis() - otaRestartAt) >= 0)
    {
        otaRestartPending = false;
        ESP.restart();
    }

    if (configResetRestartPending && (long)(millis() - configResetRestartAt) >= 0)
    {
        configResetRestartPending = false;
        ESP.restart();
    }

    if (networkRestartPending && (long)(millis() - networkRestartAt) >= 0)
    {
        networkRestartPending = false;
        Serial.println("Restarting controller after network configuration change...");
        ESP.restart();
    }

    // Keep the COMMON loop responsive; APPLICATION yields in its own task.
    delay(1);
}
