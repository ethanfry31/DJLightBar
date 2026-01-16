import serial
import tkinter as tk
from tkinter import ttk
import threading
import time
import random

# ---------------- Serial Setup ----------------
arduino = serial.Serial('COM7', 9600, timeout=1)
time.sleep(2)

# ---------------- Control Flags ----------------
stop_thread = False
thread_lock = threading.Lock()

# ---------------- GUI Setup ----------------
root = tk.Tk()
root.title("Arduino Lights Controller")
root.geometry("520x520")

notebook = ttk.Notebook(root)
notebook.pack(fill="both", expand=True)

# ---------------- Functions ----------------
def safe_log(message):
    def append():
        log_box.config(state="normal")
        log_box.insert(tk.END, message + "\n")
        log_box.see(tk.END)
        log_box.config(state="disabled")
    root.after(0, append)

def send_command(cmd):
    arduino.write((cmd + '\n').encode())
    safe_log(f"Sent: {cmd}")

def set_bpm(val):
    send_command(f"bpm:{val}")

# ---------------- Random Sequence ----------------
def run_random_sequence():
    global stop_thread
    with thread_lock:
        stop_thread = False

    try:
        duration = int(seq_duration.get())
        if duration <= 0:
            raise ValueError
    except ValueError:
        duration = 30
        safe_log("Invalid duration — using 30s")

    safe_log(f"Random sequence started ({duration}s)")
    end_time = time.time() + duration

    while time.time() < end_time:
        with thread_lock:
            if stop_thread:
                safe_log("Random sequence stopped")
                return
        send_command(str(random.randint(1, 8)))
        time.sleep(0.6)

    safe_log("Random sequence finished")

def start_random_sequence():
    threading.Thread(target=run_random_sequence, daemon=True).start()

# ---------------- Presets ----------------
def run_preset(index):
    def preset_thread():
        global stop_thread
        with thread_lock:
            stop_thread = False
        send_command(f"preset:{index}")
    threading.Thread(target=preset_thread, daemon=True).start()

def stop_all():
    global stop_thread
    with thread_lock:
        stop_thread = True
    send_command("all off")

# ---------------- LED Selection ----------------
def send_selected_leds(state):
    selected = []
    if red_var.get(): selected.append("red")
    if blue_var.get(): selected.append("blue")
    if green_var.get(): selected.append("green")
    if white_var.get(): selected.append("white")

    if not selected:
        safe_log("No LEDs selected")
        return

    send_command(" ".join(selected) + f" {state}")

# ================= TABS =================

tab_effects = ttk.Frame(notebook)
tab_presets = ttk.Frame(notebook)
tab_bpm = ttk.Frame(notebook)
tab_leds = ttk.Frame(notebook)
tab_random = ttk.Frame(notebook)
tab_log = ttk.Frame(notebook)

notebook.add(tab_effects, text="Effects")
notebook.add(tab_presets, text="Presets")
notebook.add(tab_bpm, text="BPM")
notebook.add(tab_leds, text="Manual LEDs")
notebook.add(tab_random, text="Random Seq")
notebook.add(tab_log, text="Log")

# ---------- Effects ----------
effects = [
    ("Strobe", "1"),
    ("Bounce", "2"),
    ("Chase", "3"),
    ("Chaos", "4"),
    ("Wave", "5"),
    ("Blink Alternate", "6"),
    ("Random Fade", "7"),
    ("White Strobe", "8"),
    ("All On", "all on"),
    ("All Off", "all off")
]

for text, cmd in effects:
    tk.Button(
        tab_effects,
        text=text,
        width=25,
        command=lambda c=cmd: send_command(c)
    ).pack(pady=4)

# ---------- Presets ----------
tk.Button(tab_presets, text="Party Mode", width=25,
          command=lambda: run_preset(0)).pack(pady=6)
tk.Button(tab_presets, text="Chill Mode", width=25,
          command=lambda: run_preset(1)).pack(pady=6)
tk.Button(tab_presets, text="Knight Rider", width=25,
          command=lambda: run_preset(2)).pack(pady=6)

# ---------- BPM ----------
bpm_slider = tk.Scale(
    tab_bpm, from_=30, to=300,
    orient=tk.HORIZONTAL,
    label="Beats Per Minute",
    command=set_bpm
)
bpm_slider.set(92)
bpm_slider.pack(fill="x", padx=20, pady=20)

# ---------- Manual LEDs ----------
red_var = tk.BooleanVar()
blue_var = tk.BooleanVar()
green_var = tk.BooleanVar()
white_var = tk.BooleanVar()

tk.Checkbutton(tab_leds, text="Red", variable=red_var).pack(anchor="w", padx=20)
tk.Checkbutton(tab_leds, text="Blue", variable=blue_var).pack(anchor="w", padx=20)
tk.Checkbutton(tab_leds, text="Green", variable=green_var).pack(anchor="w", padx=20)
tk.Checkbutton(tab_leds, text="White", variable=white_var).pack(anchor="w", padx=20)

tk.Button(tab_leds, text="Selected ON", width=25,
          command=lambda: send_selected_leds("on")).pack(pady=6)
tk.Button(tab_leds, text="Selected OFF", width=25,
          command=lambda: send_selected_leds("off")).pack(pady=6)

# ---------- Random Sequence ----------
tk.Label(tab_random, text="Duration (seconds):").pack(pady=5)
seq_duration = tk.Entry(tab_random, width=10)
seq_duration.insert(0, "30")
seq_duration.pack(pady=5)

tk.Button(tab_random, text="Start Random Sequence",
          width=25, command=start_random_sequence).pack(pady=6)
tk.Button(tab_random, text="Stop Sequence",
          width=25, command=stop_all).pack(pady=6)

# ---------- Log ----------
log_box = tk.Text(tab_log, wrap="word", state="disabled")
log_box.pack(fill="both", expand=True, padx=10, pady=10)

# ---------- Exit ----------
def on_close():
    stop_all()
    arduino.close()
    root.destroy()

root.protocol("WM_DELETE_WINDOW", on_close)
root.mainloop()
arduino.close()
