#include "vh_http.h"

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef long i64;
#define SYS_read 3
#define SYS_write 4
#define SYS_open 5
#define SYS_close 6
#define SYS_getuid 24
#define SYS_accept 30
#define SYS_socket 97
#define SYS_bind 104
#define SYS_listen 106
#define VH_EINTR 4
static inline i64 vh_syscall6(i64 n,i64 a1,i64 a2,i64 a3,i64 a4,i64 a5,i64 a6) {
 register i64 r10 __asm__("r10")=a4; register i64 r8 __asm__("r8")=a5; register i64 r9 __asm__("r9")=a6;
 i64 result; unsigned char error;
 __asm__ volatile("syscall; setc %1":"=a"(result),"=qm"(error):"a"(n),"D"(a1),"S"(a2),"d"(a3),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");
 return error ? -result : result;
}
static inline i64 vh_syscall3(i64 n,i64 a1,i64 a2,i64 a3){return vh_syscall6(n,a1,a2,a3,0,0,0);}
struct vh_sockaddr_in {u8 length;u8 family;unsigned short port_be;u32 address_be;u8 zero[8];} __attribute__((packed));
struct vh_notification {u32 type,request_id,priority,message_id,target_id,user_id,unknown1,unknown2,app_id,error_number,unknown3;u8 use_icon;u8 message[1024];u8 icon_uri[1024];u8 unknown[1024];} __attribute__((packed));
static void vh_copy(u8 *dst,const char *src,u32 limit){u32 i=0;while(i<limit&&src[i]){dst[i]=(u8)src[i];++i;}}
static i64 vh_write_all(i64 fd,const char *data,u64 length);
static int vh_notify(const char *message){
 struct vh_notification request;u8 *bytes=(u8 *)&request;
 for(u32 i=0;i<(u32)sizeof(request);++i)bytes[i]=0;
 vh_copy(request.message,message,sizeof(request.message)-1);
 i64 fd=vh_syscall3(SYS_open,(i64)"/dev/notification0",1,0);
 if(fd<0)return 0;
 i64 written=vh_write_all(fd,(const char *)&request,(u64)sizeof(request));
 vh_syscall3(SYS_close,fd,0,0);
 return written==(i64)sizeof(request);
}
static i64 vh_write_all(i64 fd,const char *data,u64 length){
 u64 offset=0;
 while(offset<length){
  i64 n=vh_syscall3(SYS_write,fd,(i64)(data+offset),(i64)(length-offset));
  if(n==-VH_EINTR)continue;
  if(n<=0||(u64)n>length-offset)return n;
  offset+=(u64)n;
 }
 return(i64)offset;
}
static long vh_socket_read(void *context,char *buffer,size_t capacity){
 return (long)vh_syscall3(SYS_read,(i64)context,(i64)buffer,(i64)capacity);
}
static const char vh_home_response[]="HTTP/1.1 200 OK\\r\\nContent-Type: text/html; charset=utf-8\\r\\nCache-Control: no-store\\r\\nConnection: close\\r\\nContent-Length: 2592\\r\\n\\r\\n<!doctype html><html><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>VH HEN</title><style>*{box-sizing:border-box}body{margin:0;background:#09090b;color:#f4f4f5;font:16px -apple-system,BlinkMacSystemFont,Segoe UI,sans-serif;min-height:100vh;display:grid;place-items:center;padding:24px}.wrap{width:min(560px,100%)}.mark{font-size:12px;letter-spacing:.24em;color:#a1a1aa}.panel{margin-top:18px;border:1px solid #27272a;border-radius:18px;background:#121214;padding:24px}.title{font-size:30px;font-weight:700;letter-spacing:-.04em}.muted{color:#a1a1aa;font-size:13px}.status{margin:22px 0;padding:14px;border:1px solid #27272a;border-radius:12px;display:flex;justify-content:space-between;gap:12px}.dot{color:#a3e635}input{width:100%;margin:10px 0;padding:14px;background:#09090b;border:1px solid #3f3f46;border-radius:10px;color:#fff;font:inherit}button{width:100%;padding:14px;border:0;border-radius:10px;background:#f4f4f5;color:#09090b;font-weight:700;font-size:15px}#result{min-height:20px;margin-top:12px;color:#a1a1aa;font-size:13px}</style></head><body><main class=\"wrap\"><div class=\"mark\">VH PROJECTS / LOCAL MANAGER</div><section class=\"panel\"><div class=\"title\">VH HEN</div><div class=\"muted\">First-session runtime / local control panel</div><div class=\"status\"><span>Runtime status</span><strong id=\"state\">Checking...</strong></div><div class=\"muted\">PS4 system notification</div><input id=\"message\" maxlength=\"120\" placeholder=\"Enter a short message\" value=\"VH HEN is running\"><button id=\"send\">Send notification</button><div id=\"result\"></div></section><p class=\"muted\">Local-only interface / port 9021 / no firmware changes</p></main><script>(function(){function status(){var x=new XMLHttpRequest();x.open(\"GET\",\"/status\",true);x.onreadystatechange=function(){if(x.readyState===4){var el=document.getElementById(\"state\");if(x.status===200){try{var d=JSON.parse(x.responseText);el.textContent=d.version+\" / \"+d.state;el.className=\"dot\";}catch(e){el.textContent=\"Invalid response\";}}else{el.textContent=\"Unavailable\";}}};x.send();}document.getElementById(\"send\").onclick=function(){var m=document.getElementById(\"message\").value;if(!m){document.getElementById(\"result\").textContent=\"Enter a message first.\";return;}var x=new XMLHttpRequest();x.open(\"GET\",\"/notify?message=\"+encodeURIComponent(m),true);x.onreadystatechange=function(){if(x.readyState===4){document.getElementById(\"result\").textContent=x.status===202?\"Notification sent.\":\"Notification failed (\"+x.status+\").\";}};x.send();};status();})();</script></body></html>";
static const char vh_home_response[]="HTTP/1.1 200 OK\\r\\nContent-Type: text/html; charset=utf-8\\r\\nCache-Control: no-store\\r\\nConnection: close\\r\\nContent-Length: 2597\\r\\n\\r\\n<!doctype html><html><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>VH HEN</title><style>*{box-sizing:border-box}body{margin:0;background:#09090b;color:#f4f4f5;font:16px -apple-system,BlinkMacSystemFont,Segoe UI,sans-serif;min-height:100vh;display:grid;place-items:center;padding:24px}.wrap{width:100%;max-width:560px}.mark{font-size:12px;letter-spacing:.24em;color:#a1a1aa}.panel{margin-top:18px;border:1px solid #27272a;border-radius:18px;background:#121214;padding:24px}.title{font-size:30px;font-weight:700;letter-spacing:-.04em}.muted{color:#a1a1aa;font-size:13px}.status{margin:22px 0;padding:14px;border:1px solid #27272a;border-radius:12px;display:flex;justify-content:space-between;gap:12px}.dot{color:#a3e635}input{width:100%;margin:10px 0;padding:14px;background:#09090b;border:1px solid #3f3f46;border-radius:10px;color:#fff;font:inherit}button{width:100%;padding:14px;border:0;border-radius:10px;background:#f4f4f5;color:#09090b;font-weight:700;font-size:15px}#result{min-height:20px;margin-top:12px;color:#a1a1aa;font-size:13px}</style></head><body><main class=\"wrap\"><div class=\"mark\">VH PROJECTS / LOCAL MANAGER</div><section class=\"panel\"><div class=\"title\">VH HEN</div><div class=\"muted\">First-session runtime / local control panel</div><div class=\"status\"><span>Runtime status</span><strong id=\"state\">Checking...</strong></div><div class=\"muted\">PS4 system notification</div><input id=\"message\" maxlength=\"120\" placeholder=\"Enter a short message\" value=\"VH HEN is running\"><button id=\"send\">Send notification</button><div id=\"result\"></div></section><p class=\"muted\">Local-only interface / port 9021 / no firmware changes</p></main><script>(function(){function status(){var x=new XMLHttpRequest();x.open(\"GET\",\"/status\",true);x.onreadystatechange=function(){if(x.readyState===4){var el=document.getElementById(\"state\");if(x.status===200){try{var d=JSON.parse(x.responseText);el.textContent=d.version+\" / \"+d.state;el.className=\"dot\";}catch(e){el.textContent=\"Invalid response\";}}else{el.textContent=\"Unavailable\";}}};x.send();}document.getElementById(\"send\").onclick=function(){var m=document.getElementById(\"message\").value;if(!m){document.getElementById(\"result\").textContent=\"Enter a message first.\";return;}var x=new XMLHttpRequest();x.open(\"GET\",\"/notify?message=\"+encodeURIComponent(m),true);x.onreadystatechange=function(){if(x.readyState===4){document.getElementById(\"result\").textContent=x.status===202?\"Notification sent.\":\"Notification failed (\"+x.status+\").\";}};x.send();};status();})();</script></body></html>";
static const char vh_status_response[]=
 "HTTP/1.1 200 OK\r\n"
 "Content-Type: application/json; charset=utf-8\r\n"
 "Cache-Control: no-store\r\n"
 "Connection: close\r\n"
 "Content-Length: 98\r\n\r\n"
 "{\"name\":\"VH HEN\",\"version\":\"0.1.1-alpha\",\"state\":\"active\",\"uid\":0,\"services\":[\"status\",\"notify\"]}\n";
static const char vh_not_found_response[]=
 "HTTP/1.1 404 Not Found\r\nContent-Type: application/json\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: 22\r\n\r\n{\"error\":\"not_found\"}\n";
static const char vh_method_response[]=
 "HTTP/1.1 405 Method Not Allowed\r\nAllow: GET\r\nContent-Type: application/json\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: 31\r\n\r\n{\"error\":\"method_not_allowed\"}\n";
static const char vh_notify_response[]="HTTP/1.1 202 Accepted\r\nContent-Type: application/json\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: 12\r\n\r\n{\"ok\":true}\n";
static const char vh_notify_failed_response[]="HTTP/1.1 503 Service Unavailable\r\nContent-Type: application/json\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: 13\r\n\r\n{\"ok\":false}\n";
static const char vh_bad_request_response[]=
 "HTTP/1.1 400 Bad Request\r\nContent-Type: application/json\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: 24\r\n\r\n{\"error\":\"bad_request\"}\n";
static void vh_send_route(i64 client, vh_http_route route, const char *request, size_t request_length) {
 const char *response=vh_bad_request_response;
 u64 length=sizeof(vh_bad_request_response)-1U;
 if(route==VH_HTTP_HOME){response=vh_home_response;length=sizeof(vh_home_response)-1U;}
 else if(route==VH_HTTP_HOME){response=vh_home_response;length=sizeof(vh_home_response)-1U;}
 else if(route==VH_HTTP_STATUS){response=vh_status_response;length=sizeof(vh_status_response)-1U;}
 else if(route==VH_HTTP_NOT_FOUND){response=vh_not_found_response;length=sizeof(vh_not_found_response)-1U;}
 else if(route==VH_HTTP_METHOD_NOT_ALLOWED){response=vh_method_response;length=sizeof(vh_method_response)-1U;}
 else if(route==VH_HTTP_NOTIFY){char message[160];if(vh_http_decode_notification(request,request_length,message,sizeof(message))&&vh_notify(message)){response=vh_notify_response;length=sizeof(vh_notify_response)-1U;}else{response=vh_notify_failed_response;length=sizeof(vh_notify_failed_response)-1U;}}
 vh_write_all(client,response,length);
}
__attribute__((used,noinline,section(".text.vh_payload_entry")))
void *vh_payload_entry(void *unused){
 (void)unused;
 if(vh_syscall3(SYS_getuid,0,0,0)!=0){vh_notify("VH HEN: privilege check failed");return(void *)10;}
 i64 server=vh_syscall3(SYS_socket,2,1,0);
 if(server<0){vh_notify("VH HEN: socket creation failed");return(void *)11;}
 struct vh_sockaddr_in address;u8 *address_bytes=(u8 *)&address;
 for(u32 i=0;i<(u32)sizeof(address);++i)address_bytes[i]=0;
 address.length=(u8)sizeof(address);address.family=2;address.port_be=0x3D23;address.address_be=0x0100007fU;
 if(vh_syscall3(SYS_bind,server,(i64)&address,(i64)sizeof(address))<0){vh_syscall3(SYS_close,server,0,0);vh_notify("VH HEN: port 9021 bind failed");return(void *)12;}
 if(vh_syscall3(SYS_listen,server,4,0)<0){vh_syscall3(SYS_close,server,0,0);vh_notify("VH HEN: listen failed");return(void *)13;}
 vh_notify("VH HEN 0.1.1: runtime online on port 9021");
 for(;;){i64 client=vh_syscall3(SYS_accept,server,0,0);if(client<0){if(client==-VH_EINTR)continue;vh_notify("VH HEN: status listener stopped");break;}char request[512];i64 received=(i64)vh_http_read_request_line(vh_socket_read,(void *)client,request,sizeof(request),VH_EINTR);vh_http_route route=received>0?vh_http_route_request(request,(size_t)received):VH_HTTP_BAD_REQUEST;vh_send_route(client,route,request,(size_t)(received>0?received:0));vh_syscall3(SYS_close,client,0,0);}
 vh_syscall3(SYS_close,server,0,0);return(void *)14;
}
