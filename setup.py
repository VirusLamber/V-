import os
import zipfile
import subprocess
import winreg
import ctypes
import requests
import customtkinter as ctk
from tkinter import filedialog, messagebox
from win32com.client import Dispatch
from threading import Thread

ctk.set_appearance_mode("dark")
ctk.set_default_color_theme("blue")

class ModernInstaller(ctk.CTk):
    def __init__(self):
        super().__init__()

        self.title("VPlus Setup")
        self.geometry("600x480")
        
        self.download_url = "https://www.dropbox.com/scl/fi/8felu5cw22qkf4gybxen2/bin.zip?rlkey=8tke98rf6hjyodof58c3e43vb&st=e36dl1kb&dl=1"
        self.temp_zip = os.path.join(os.environ["TEMP"], "vplus_bin.zip")

        self.install_path = ctk.StringVar(value="C:\\VPlus_Project")
        self.add_path_var = ctk.BooleanVar(value=True)
        self.create_shortcut_var = ctk.BooleanVar(value=True)

        self.setup_ui()

    def setup_ui(self):
        self.grid_columnconfigure(0, weight=1)
        
        self.header = ctk.CTkFrame(self, height=60, corner_radius=0)
        self.header.grid(row=0, column=0, sticky="nsew", pady=(0, 20))
        ctk.CTkLabel(self.header, text="VPlus Online Installer", font=("Segoe UI", 24, "bold")).pack(pady=10)

        self.main_frame = ctk.CTkFrame(self, fg_color="transparent")
        self.main_frame.grid(row=1, column=0, padx=30, sticky="nsew")

        ctk.CTkLabel(self.main_frame, text="Куда установить программу:").pack(anchor="w")
        p_frame = ctk.CTkFrame(self.main_frame, fg_color="transparent")
        p_frame.pack(fill="x", pady=5)
        ctk.CTkEntry(p_frame, textvariable=self.install_path).pack(side="left", fill="x", expand=True, padx=(0, 10))
        ctk.CTkButton(p_frame, text="Обзор", width=90, command=self.browse).pack(side="right")

        # Опции
        self.opt_frame = ctk.CTkFrame(self.main_frame)
        self.opt_frame.pack(fill="x", pady=20, ipady=10)
        ctk.CTkCheckBox(self.opt_frame, text="Добавить в PATH", variable=self.add_path_var).pack(anchor="w", padx=20, pady=5)
        ctk.CTkCheckBox(self.opt_frame, text="Создать ярлык", variable=self.create_shortcut_var).pack(anchor="w", padx=20, pady=5)

        # Прогресс
        self.status_label = ctk.CTkLabel(self, text="Нажмите 'Установить' для начала загрузки", text_color="gray")
        self.status_label.grid(row=2, column=0)
        
        self.progress = ctk.CTkProgressBar(self, width=540)
        self.progress.set(0)
        self.progress.grid(row=3, column=0, pady=10)

        self.install_btn = ctk.CTkButton(self, text="СКАЧАТЬ И УСТАНОВИТЬ", height=45, 
                                         font=("Segoe UI", 16, "bold"), command=self.start_thread)
        self.install_btn.grid(row=4, column=0, pady=20, padx=30, sticky="ew")

    def browse(self):
        path = filedialog.askdirectory()
        if path: self.install_path.set(path.replace("/", "\\"))

    def start_thread(self):
        # Запускаем в отдельном потоке, чтобы окно не "умерло" при скачивании
        Thread(target=self.run_install, daemon=True).start()

    def run_install(self):
        target = self.install_path.get()
        self.install_btn.configure(state="disabled")

        try:
            # 1. СКАЧИВАНИЕ
            self.status_label.configure(text="Скачивание архива (может занять время)...", text_color="#3498db")
            response = requests.get(self.download_url, stream=True)
            total_size = int(response.headers.get('content-length', 0))
            
            with open(self.temp_zip, "wb") as f:
                downloaded = 0
                for data in response.iter_content(chunk_size=4096):
                    downloaded += len(data)
                    f.write(data)
                    if total_size > 0:
                        self.progress.set(downloaded / total_size * 0.7) # 70% на скачку
            
            # 2. РАСПАКОВКА
            self.status_label.configure(text="Распаковка файлов...", text_color="#f1c40f")
            os.makedirs(target, exist_ok=True)
            with zipfile.ZipFile(self.temp_zip, 'r') as z:
                z.extractall(target)
            self.progress.set(0.9)

            # 3. НАСТРОЙКИ
            if self.add_path_var.get():
                self.add_to_path(target)
            
            # Удаляем временный файл
            if os.path.exists(self.temp_zip):
                os.remove(self.temp_zip)

            self.progress.set(1.0)
            self.status_label.configure(text="Установка завершена!", text_color="#2ecc71")
            messagebox.showinfo("Успех", "VPlus успешно установлена!")
            
            # Запуск CMD
            subprocess.Popen(f'start cmd /k "cd /d {target} && vplus"', shell=True)
            self.destroy()

        except Exception as e:
            messagebox.showerror("Ошибка", f"Ошибка: {str(e)}")
            self.install_btn.configure(state="normal")

    def add_to_path(self, path):
        try:
            key = winreg.OpenKey(winreg.HKEY_CURRENT_USER, r'Environment', 0, winreg.KEY_ALL_ACCESS)
            curr_path, _ = winreg.QueryValueEx(key, 'Path')
            if path.lower() not in curr_path.lower():
                winreg.SetValueEx(key, 'Path', 0, winreg.REG_EXPAND_SZ, f"{curr_path};{path}")
                ctypes.windll.user32.SendMessageTimeoutW(0xFFFF, 0x001A, 0, 'Environment', 0x0002, 5000, ctypes.byref(ctypes.c_long()))
        except: pass

if __name__ == "__main__":
    app = ModernInstaller()
    app.mainloop()
