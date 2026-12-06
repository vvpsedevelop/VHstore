#!/usr/bin/env python3
"""VHstore Desktop — LAN companion for a GoldHEN-enabled PS4."""
from __future__ import annotations
import json, socket, threading, urllib.request, uuid, sys
from pathlib import Path
import tkinter as tk
from tkinter import messagebox, ttk

APP_NAME = "VHstore Desktop"
DISCOVERY_REQUEST = b"VHSTORE_DISCOVER_V1"
DISCOVERY_PREFIX = "VHSTORE_CONSOLE_V1 "
DISCOVERY_PORT = 38741
API_PORT = 38742
CATALOG_URL = "https://raw.githubusercontent.com/vvpsedevelop/VHstore/main/catalog/catalog.json"
if getattr(sys, "frozen", False):
    ROOT = Path(getattr(sys, "_MEIPASS", Path(sys.executable).parent))
else:
    ROOT = Path(__file__).resolve().parents[1]
CATALOG_PATH = ROOT / "catalog" / "catalog.json"

def load_catalog():
    try:
        data = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))
        return [x for x in data.get("items", []) if isinstance(x, dict)]
    except (OSError, json.JSONDecodeError):
        return []

def http_json(url, payload=None, timeout=5.0):
    body = None if payload is None else json.dumps(payload).encode("utf-8")
    headers = {"Accept":"application/json","User-Agent":"VHstore-Desktop/0.1"}
    if body is not None: headers["Content-Type"] = "application/json"
    req = urllib.request.Request(url, data=body, headers=headers, method="POST" if body is not None else "GET")
    with urllib.request.urlopen(req, timeout=timeout) as response:
        if response.status < 200 or response.status >= 300: raise RuntimeError(f"HTTP {response.status}")
        return json.loads(response.read(1024*1024).decode("utf-8"))

def discover_consoles(timeout=1.8):
    import time
    found = {}
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
        sock.settimeout(0.25)
        sock.sendto(DISCOVERY_REQUEST, ("255.255.255.255", DISCOVERY_PORT))
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try: raw, address = sock.recvfrom(2048)
            except socket.timeout: continue
            prefix = DISCOVERY_PREFIX.encode("ascii")
            if not raw.startswith(prefix): continue
            try:
                info = json.loads(raw[len(prefix):].decode("utf-8"))
                ip = str(info.get("ip") or address[0])
                if ip == address[0] and info.get("protocol") == 1:
                    info["ip"], info["port"] = ip, int(info.get("port", API_PORT))
                    found[ip] = info
            except (ValueError, TypeError, UnicodeDecodeError): continue
    finally: sock.close()
    return list(found.values())

class VHstoreDesktop:
    def __init__(self, root):
        self.root = root
        self.root.title(APP_NAME); self.root.geometry("980x660"); self.root.minsize(820,560)
        self.root.configure(bg="#09090b")
        self.items, self.console, self.pair_token = load_catalog(), None, None
        self._build(); self._populate()

    def _build(self):
        style = ttk.Style(); style.theme_use("clam")
        style.configure("Treeview",background="#171719",foreground="#ededed",fieldbackground="#171719",rowheight=34,borderwidth=0)
        style.configure("Treeview.Heading",background="#242427",foreground="#d4d4d8")
        style.configure("TButton",padding=8); style.configure("TLabel",background="#09090b",foreground="#ededed")
        top=tk.Frame(self.root,bg="#09090b"); top.pack(fill="x",padx=24,pady=(22,8))
        tk.Label(top,text="VH",fg="#f4f4f5",bg="#09090b",font=("Segoe UI",28,"bold")).pack(side="left")
        tk.Label(top,text="STORE  DESKTOP",fg="#a1a1aa",bg="#09090b",font=("Segoe UI",12,"bold")).pack(side="left",padx=10,pady=(12,0))
        self.status=tk.StringVar(value="PS4 не подключена")
        tk.Label(top,textvariable=self.status,fg="#a1a1aa",bg="#09090b").pack(side="right",pady=(15,0))
        conn=tk.Frame(self.root,bg="#141416",padx=14,pady=12); conn.pack(fill="x",padx=24,pady=10)
        tk.Label(conn,text="КОНСОЛЬ В ЛОКАЛЬНОЙ СЕТИ",bg="#141416",fg="#d4d4d8",font=("Segoe UI",9,"bold")).grid(row=0,column=0,columnspan=5,sticky="w")
        self.ip_var=tk.StringVar(); self.code_var=tk.StringVar()
        tk.Label(conn,text="IP PS4",bg="#141416",fg="#a1a1aa").grid(row=1,column=0,sticky="w",pady=(8,0))
        ttk.Entry(conn,textvariable=self.ip_var,width=19).grid(row=1,column=1,padx=(8,18),pady=(8,0))
        tk.Label(conn,text="Код сопряжения",bg="#141416",fg="#a1a1aa").grid(row=1,column=2,sticky="w",pady=(8,0))
        ttk.Entry(conn,textvariable=self.code_var,width=16,show="•").grid(row=1,column=3,padx=8,pady=(8,0))
        ttk.Button(conn,text="Найти PS4",command=self.scan).grid(row=1,column=4,padx=(8,0),pady=(8,0))
        ttk.Button(conn,text="Подключить",command=self.pair).grid(row=2,column=4,padx=(8,0),pady=(8,0),sticky="e")
        body=tk.Frame(self.root,bg="#09090b"); body.pack(fill="both",expand=True,padx=24,pady=10)
        tk.Label(body,text="КАТАЛОГ",bg="#09090b",fg="#f4f4f5",font=("Segoe UI",15,"bold")).pack(anchor="w",pady=(0,10))
        self.table=ttk.Treeview(body,columns=("category","version","license"),show="headings",selectmode="browse")
        for col,label,width in [("category","Категория",130),("version","Версия",100),("license","Лицензия / статус",300)]:
            self.table.heading(col,text=label); self.table.column(col,width=width,stretch=(col=="license"))
        self.table.pack(fill="both",expand=True); self.table.bind("<<TreeviewSelect>>",self.show_details)
        self.details=tk.StringVar(value="Выберите программу из каталога.")
        tk.Label(body,textvariable=self.details,bg="#09090b",fg="#a1a1aa",justify="left",anchor="w",wraplength=900).pack(fill="x",pady=12)
        bottom=tk.Frame(self.root,bg="#09090b"); bottom.pack(fill="x",padx=24,pady=(0,22))
        ttk.Button(bottom,text="Обновить каталог",command=self.refresh_catalog).pack(side="left")
        ttk.Button(bottom,text="СТАРТ НА PS4",command=self.start_on_console).pack(side="right")
        tk.Label(self.root,text="ПК отправляет задание; файл загружает сама PS4. Нужны одна сеть и активный VHstore на консоли.",bg="#09090b",fg="#71717a",font=("Segoe UI",9)).pack(fill="x",padx=24,pady=(0,12))

    def _populate(self):
        for row in self.table.get_children(): self.table.delete(row)
        for item in self.items:
            iid=item.get("id","")
            if iid: self.table.insert("","end",iid=iid,values=(item.get("category","Other"),item.get("version","—"),(str(item.get("license",""))+" · "+str(item.get("downloadMode","manual")))[:90]))
        if self.table.get_children():
            self.table.selection_set(self.table.get_children()[0]); self.show_details()

    def selected_item(self):
        sel=self.table.selection()
        return next((x for x in self.items if sel and x.get("id")==sel[0]),None)

    def show_details(self,_event=None):
        item=self.selected_item()
        if item: self.details.set(f"{item.get('title','')} — {item.get('description','')}\\nИсточник: {item.get('sourceUrl','')}")

    def scan(self):
        self.status.set("Поиск PS4 в сети…")
        def work():
            devices=discover_consoles()
            self.root.after(0,lambda:self._scan_done(devices))
        threading.Thread(target=work,daemon=True).start()

    def _scan_done(self,devices):
        if not devices: self.status.set("PS4 не найдена — введите IP вручную"); return
        device=devices[0]; self.console=device; self.ip_var.set(device["ip"])
        self.status.set(f"Найдена PS4: {device.get('name',device['ip'])}")

    def pair(self):
        ip,code=self.ip_var.get().strip(),self.code_var.get().strip()
        if not ip or not code:
            messagebox.showwarning(APP_NAME,"Введите IP консоли и код сопряжения, показанный в VHstore на PS4."); return
        self.status.set("Подключение…")
        def work():
            try:
                result=http_json(f"http://{ip}:{API_PORT}/api/v1/pair",{"code":code,"client":"VHstore Desktop"})
                token=result.get("token")
                if not token: raise RuntimeError("Консоль не вернула токен сопряжения")
                self.root.after(0,lambda:self._paired(ip,token))
            except Exception as exc: self.root.after(0,lambda:self.status.set(f"Ошибка подключения: {exc}"))
        threading.Thread(target=work,daemon=True).start()

    def _paired(self,ip,token):
        self.pair_token=token; self.console={"ip":ip,"port":API_PORT}; self.status.set(f"Подключено: {ip}")

    def start_on_console(self):
        item=self.selected_item()
        if not item: messagebox.showwarning(APP_NAME,"Сначала выберите программу."); return
        if not self.pair_token or not self.console: messagebox.showwarning(APP_NAME,"Сначала подключите PS4."); return
        if item.get("downloadMode")!="official-release-page":
            messagebox.showwarning(APP_NAME,"Этот элемент пока не поддерживает автоматическую загрузку."); return
        payload={"protocol":1,"request_id":str(uuid.uuid4()),"catalog_id":item["id"],"pair_token":self.pair_token}
        ip=self.console["ip"]; self.status.set("Отправка задания на PS4…")
        def work():
            try:
                result=http_json(f"http://{ip}:{API_PORT}/api/v1/queue",payload)
                msg=result.get("message","Задание принято консолью")
                self.root.after(0,lambda:self.status.set(msg))
            except Exception as exc: self.root.after(0,lambda:self.status.set(f"PS4 не приняла задание: {exc}"))
        threading.Thread(target=work,daemon=True).start()

    def refresh_catalog(self):
        self.status.set("Обновление каталога…")
        def work():
            try:
                req=urllib.request.Request(CATALOG_URL,headers={"User-Agent":"VHstore-Desktop/0.1"})
                with urllib.request.urlopen(req,timeout=12) as response: data=json.loads(response.read(2*1024*1024).decode("utf-8"))
                items=data.get("items",[])
                if not isinstance(items,list): raise RuntimeError("Некорректный каталог")
                self.root.after(0,lambda:self._catalog_refreshed(items))
            except Exception as exc: self.root.after(0,lambda:self.status.set(f"Каталог не обновлён: {exc}"))
        threading.Thread(target=work,daemon=True).start()

    def _catalog_refreshed(self,items):
        self.items=items; self._populate(); self.status.set(f"Каталог обновлён: {len(items)} записей")

def main():
    root=tk.Tk(); VHstoreDesktop(root); root.mainloop()

if __name__=="__main__": main()
