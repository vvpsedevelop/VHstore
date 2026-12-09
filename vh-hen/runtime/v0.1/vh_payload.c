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
static void vh_notify(const char *message){
 struct vh_notification request;u8 *bytes=(u8 *)&request;
 for(u32 i=0;i<(u32)sizeof(request);++i)bytes[i]=0;
 vh_copy(request.message,message,sizeof(request.message)-1);
 i64 fd=vh_syscall3(SYS_open,(i64)"/dev/notification0",1,0);
 if(fd>=0){vh_syscall3(SYS_write,fd,(i64)&request,(i64)sizeof(request));vh_syscall3(SYS_close,fd,0,0);}
}
static i64 vh_write_all(i64 fd,const char *data,u64 length){
 u64 offset=0;while(offset<length){i64 n=vh_syscall3(SYS_write,fd,(i64)(data+offset),(i64)(length-offset));if(n<=0)return n;offset+=(u64)n;}return(i64)offset;
}
static const char vh_http_response[]=
 "HTTP/1.1 200 OK\r\n"
 "Content-Type: application/json; charset=utf-8\r\n"
 "Cache-Control: no-store\r\n"
 "Connection: close\r\n"
 "Content-Length: 89\r\n\r\n"
 "{\"name\":\"VH HEN\",\"version\":\"0.1.0-alpha\",\"state\":\"active\",\"uid\":0,\"services\":[\"status\"]}\n";
__attribute__((used,noinline,section(".text.vh_payload_entry")))
void *vh_payload_entry(void *unused){
 (void)unused;
 if(vh_syscall3(SYS_getuid,0,0,0)!=0){vh_notify("VH HEN: privilege check failed");return(void *)10;}
 i64 server=vh_syscall3(SYS_socket,2,1,0);
 if(server<0){vh_notify("VH HEN: socket creation failed");return(void *)11;}
 struct vh_sockaddr_in address;u8 *address_bytes=(u8 *)&address;
 for(u32 i=0;i<(u32)sizeof(address);++i)address_bytes[i]=0;
 address.length=(u8)sizeof(address);address.family=2;address.port_be=0x3D23;
 if(vh_syscall3(SYS_bind,server,(i64)&address,(i64)sizeof(address))<0){vh_syscall3(SYS_close,server,0,0);vh_notify("VH HEN: port 9021 bind failed");return(void *)12;}
 if(vh_syscall3(SYS_listen,server,4,0)<0){vh_syscall3(SYS_close,server,0,0);vh_notify("VH HEN: listen failed");return(void *)13;}
 vh_notify("VH HEN 0.1: runtime online on port 9021");
 for(;;){i64 client=vh_syscall3(SYS_accept,server,0,0);if(client<0){vh_notify("VH HEN: status listener stopped");break;}char request[512];vh_syscall3(SYS_read,client,(i64)request,sizeof(request));vh_write_all(client,vh_http_response,sizeof(vh_http_response)-1);vh_syscall3(SYS_close,client,0,0);}
 vh_syscall3(SYS_close,server,0,0);return(void *)14;
}
