import os
import zipfile
import subprocess
import winreg
import ctypes
import customtkinter as ctk
from tkinter import filedialog, messagebox

# Настройки темы
ctk.set_appearance_mode("dark")  # "dark" или "light"
ctk.set_default_color_theme("blue")

class InstallerApp(ctk.CTk):
    def __init__(self):
        super().__init__()

        self.title("VPlus Installer")
        self.geometry("500x320")
        self.resizable(False, False)

        # Главный контейнер
        self.grid_columnconfigure(0, weight=1)
        
        # Заголовок
        self.label_title = ctk.CTkLabel(self, text="Установка VPlus", font=ctk.CTkFont(size=20, weight="bold"))
        self.label_title.grid(row=0, column=0, padx=20, pady=(20, 10))

        # Описание
        self.label_desc = ctk.CTkLabel(self, text="Выберите путь для распаковки программы:")
        self.label_desc.grid(row=1, column=0, padx=20, pady=5)

        # Выбор пути
        self.path_frame = ctk.CTkFrame(self, fg_color="transparent")
        self.path_frame.grid(row=2, column=0, padx=20, pady=10, sticky="ew")
        self.path_frame.grid_columnconfigure(0, weight=1)

        self.entry_path = ctk.CTkEntry(self.path_frame, placeholder_text="C:\\VPlus_Project")
        self.entry_path.insert(0, "C:\\VPlus_Project")
        self.entry_path.grid(row=0, column=0, padx=(0, 10), sticky="ew")

        self.btn_browse = ctk.CTkButton(self.path_frame, text="Обзор", width=80, command=self.browse_folder)
        self.btn_browse.grid(row=0, column=1)

        # Опция PATH
        self.check_path = ctk.CTkCheckBox(self, text="Добавить в переменную среды PATH (рекомендуется)")
        self.check_path.select()
        self.check_path.grid(row=3, column=0, padx=20, pady=10, sticky="w")

        # Кнопка установки
        self.btn_install = ctk.CTkButton(self, text="УСТАНОВИТЬ", font=ctk.CTkFont(weight="bold"), 
                                        height=40, command=self.start_install)
        self.btn_install.grid(row=4, column=0, padx=20, pady=20, sticky="ew")

        # Прогресс бар (скрыт до начала)
        self.progress = ctk.CTkProgressBar(self, mode="indeterminate")

    def browse_folder(self):
        path = filedialog.askdirectory(initialdir="C:\\")
        if path:
            self.entry_path.delete(0, "end")
            self.entry_path.insert(0, path.replace("/", "\\"))

    def add_to_path(self, folder_path):
        try:
            key = winreg.OpenKey(winreg.HKEY_CURRENT_USER, r'Environment', 0, winreg.KEY_ALL_ACCESS)
            try:
                current_path, _ = winreg.QueryValueEx(key, 'Path')
            except FileNotFoundError:
                current_path = ''

            if folder_path.lower() not in current_path.lower():
                new_path = f"{current_path};{folder_path}" if current_path else folder_path
                winreg.SetValueEx(key, 'Path', 0, winreg.REG_EXPAND_SZ, new_path)
                # Магия: уведомляем Windows об изменениях без перезагрузки
                ctypes.windll.user32.SendMessageTimeoutW(0xFFFF, 0x001A, 0, 'Environment', 0x0002, 5000, ctypes.byref(ctypes.c_long()))
        except Exception as e:
            print(f"Ошибка PATH: {e}")

    def start_install(self):
        zip_name = "bin.zip" # Ваш файл должен быть рядом
        target_dir = self.entry_path.get()

        if not os.path.exists(zip_name):
            messagebox.showerror("Ошибка", f"Архив {zip_name} не найден!")
            return

        self.btn_install.configure(state="disabled", text="Установка...")
        self.progress.grid(row=5, column=0, padx=20, pady=0, sticky="ew")
        self.progress.start()

        try:
            # Распаковка
            os.makedirs(target_dir, exist_ok=True)
            with zipfile.ZipFile(zip_name, 'r') as zip_ref:
                zip_ref.extractall(target_dir)

            # Добавление в PATH
            if self.check_path.get():
                self.add_to_path(target_dir)

            messagebox.showinfo("Успех", "Программа установлена!")
            
            # Запуск CMD с командой vplus
            # /k оставляет окно открытым, чтобы пользователь увидел результат
            cmd_command = f'start cmd /k "cd /d {target_dir} && title VPlus Console && vplus"'
            subprocess.Popen(cmd_command, shell=True)
            
            self.destroy()

        except Exception as e:
            self.progress.stop()
            self.btn_install.configure(state="normal", text="УСТАНОВИТЬ")
            messagebox.showerror("Ошибка", f"Произошел сбой: {e}")

if __name__ == "__main__":
    app = InstallerApp()
    app.mainloop()
