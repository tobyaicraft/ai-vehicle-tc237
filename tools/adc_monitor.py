"""
TC237 Sensor Monitor — IR Distance + Ultrasonic
- Serial: PL2303 USB-TTL (115200, 8N1)
- Protocol: "L:xxxx,R:xxxx,U:xxx\r\n"
- IR: GP2Y0A21YK0F (10-80cm, analog)
- Ultrasonic: HC-SR04 (2-400cm, pulse width)
"""

import serial
import serial.tools.list_ports
import threading
import time
from collections import deque

import tkinter as tk
from tkinter import ttk, messagebox
import matplotlib
matplotlib.use("TkAgg")
from matplotlib.figure import Figure
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
import matplotlib.animation as animation

# --- Configuration ---
BAUD_RATE = 115200
ADC_MAX = 4095
VAREF = 5.0
HISTORY_SIZE = 200

# --- Color Palette ---
BG_COLOR = "#1e1e2e"
FG_COLOR = "#cdd6f4"
ACCENT_L = "#89b4fa"    # Left IR - blue
ACCENT_R = "#f38ba8"    # Right IR - pink
ACCENT_U = "#a6e3a1"    # Ultrasonic - green
WARN_COLOR = "#f9e2af"
DANGER_COLOR = "#f38ba8"
CHART_BG = "#181825"
GRID_COLOR = "#313244"


def adc_to_voltage(adc_val):
    return adc_val / ADC_MAX * VAREF


def voltage_to_distance_cm(voltage):
    """GP2Y0A21YK0F approximate conversion."""
    if voltage < 0.3:
        return 80.0
    if voltage > 3.2:
        return 10.0
    try:
        dist = 29.988 * pow(voltage, -1.173)
    except (ValueError, ZeroDivisionError):
        return 80.0
    return max(10.0, min(80.0, dist))


class SensorMonitorApp:
    def __init__(self, root):
        self.root = root
        self.root.title("TC237 Sensor Monitor")
        self.root.configure(bg=BG_COLOR)
        self.root.geometry("1100x750")
        self.root.minsize(900, 650)

        self.serial_port = None
        self.running = False

        self.ir_left = 0
        self.ir_right = 0
        self.us_dist = 0

        self.left_history = deque([0] * HISTORY_SIZE, maxlen=HISTORY_SIZE)
        self.right_history = deque([0] * HISTORY_SIZE, maxlen=HISTORY_SIZE)
        self.us_history = deque([0] * HISTORY_SIZE, maxlen=HISTORY_SIZE)

        self._build_ui()
        self._start_animation()

    def _build_ui(self):
        style = ttk.Style()
        style.theme_use("clam")
        style.configure("Dark.TFrame", background=BG_COLOR)
        style.configure("Dark.TLabel", background=BG_COLOR, foreground=FG_COLOR,
                        font=("Segoe UI", 10))
        style.configure("Title.TLabel", background=BG_COLOR, foreground=ACCENT_L,
                        font=("Segoe UI", 13, "bold"))
        style.configure("TitleR.TLabel", background=BG_COLOR, foreground=ACCENT_R,
                        font=("Segoe UI", 13, "bold"))
        style.configure("TitleU.TLabel", background=BG_COLOR, foreground=ACCENT_U,
                        font=("Segoe UI", 13, "bold"))
        style.configure("Big.TLabel", background=BG_COLOR, foreground=FG_COLOR,
                        font=("Consolas", 32, "bold"))
        style.configure("Dist.TLabel", background=BG_COLOR, foreground=ACCENT_U,
                        font=("Consolas", 22, "bold"))
        style.configure("Stat.TLabel", background=BG_COLOR, foreground=FG_COLOR,
                        font=("Consolas", 12))

        # --- Top bar ---
        top = ttk.Frame(self.root, style="Dark.TFrame")
        top.pack(fill=tk.X, padx=15, pady=(10, 5))

        ttk.Label(top, text="TC237 Sensor Monitor",
                  style="Title.TLabel").pack(side=tk.LEFT)

        self.btn_connect = ttk.Button(top, text="Connect", command=self._toggle_connect)
        self.btn_connect.pack(side=tk.RIGHT, padx=(5, 0))

        ttk.Button(top, text="Refresh", command=self._refresh_ports).pack(
            side=tk.RIGHT, padx=(5, 0))

        self.combo_port = ttk.Combobox(top, width=25, state="readonly")
        self.combo_port.pack(side=tk.RIGHT, padx=(5, 0))

        ttk.Label(top, text="COM Port:", style="Dark.TLabel").pack(side=tk.RIGHT)

        self.status_var = tk.StringVar(value="Disconnected")
        ttk.Label(top, textvariable=self.status_var, style="Dark.TLabel").pack(
            side=tk.RIGHT, padx=(15, 10))

        # --- Chart ---
        chart_frame = ttk.Frame(self.root, style="Dark.TFrame")
        chart_frame.pack(fill=tk.BOTH, expand=True, padx=15, pady=5)

        self.fig = Figure(figsize=(9, 3), dpi=100, facecolor=CHART_BG)
        self.ax = self.fig.add_subplot(111)
        self._setup_chart()

        self.canvas = FigureCanvasTkAgg(self.fig, master=chart_frame)
        self.canvas.get_tk_widget().pack(fill=tk.BOTH, expand=True)

        # --- Bottom: Left IR | Car Visual | Right IR ---
        bottom = ttk.Frame(self.root, style="Dark.TFrame")
        bottom.pack(fill=tk.BOTH, padx=15, pady=(5, 10))

        # Left IR panel
        left_panel = ttk.Frame(bottom, style="Dark.TFrame", width=230)
        left_panel.pack(side=tk.LEFT, fill=tk.Y)
        left_panel.pack_propagate(False)

        ttk.Label(left_panel, text="LEFT IR (AN1)", style="Title.TLabel").pack(pady=(5, 0))
        self.lbl_left_adc = ttk.Label(left_panel, text="0", style="Big.TLabel")
        self.lbl_left_adc.pack()
        self.lbl_left_volt = ttk.Label(left_panel, text="0.000 V", style="Stat.TLabel")
        self.lbl_left_volt.pack()
        self.lbl_left_dist = ttk.Label(left_panel, text="-- cm", style="Dist.TLabel")
        self.lbl_left_dist.pack(pady=(5, 0))
        self.left_gauge = tk.Canvas(left_panel, height=16, bg=CHART_BG,
                                     highlightthickness=0)
        self.left_gauge.pack(fill=tk.X, padx=15, pady=(8, 0))

        # Center: car visualization
        center_panel = ttk.Frame(bottom, style="Dark.TFrame")
        center_panel.pack(side=tk.LEFT, fill=tk.BOTH, expand=True, padx=10)

        self.car_canvas = tk.Canvas(center_panel, bg=CHART_BG, highlightthickness=0,
                                     height=220)
        self.car_canvas.pack(fill=tk.BOTH, expand=True)

        # Right IR panel
        right_panel = ttk.Frame(bottom, style="Dark.TFrame", width=230)
        right_panel.pack(side=tk.RIGHT, fill=tk.Y)
        right_panel.pack_propagate(False)

        ttk.Label(right_panel, text="RIGHT IR (AN12)", style="TitleR.TLabel").pack(
            pady=(5, 0))
        self.lbl_right_adc = ttk.Label(right_panel, text="0", style="Big.TLabel")
        self.lbl_right_adc.pack()
        self.lbl_right_volt = ttk.Label(right_panel, text="0.000 V", style="Stat.TLabel")
        self.lbl_right_volt.pack()
        self.lbl_right_dist = ttk.Label(right_panel, text="-- cm", style="Dist.TLabel")
        self.lbl_right_dist.pack(pady=(5, 0))
        self.right_gauge = tk.Canvas(right_panel, height=16, bg=CHART_BG,
                                      highlightthickness=0)
        self.right_gauge.pack(fill=tk.X, padx=15, pady=(8, 0))

        self._refresh_ports()

    def _setup_chart(self):
        self.ax.set_facecolor(CHART_BG)
        self.ax.set_xlim(0, HISTORY_SIZE)
        self.ax.set_ylim(0, 200)
        self.ax.set_ylabel("Distance (cm)", color=FG_COLOR, fontsize=10)
        self.ax.set_xlabel("Samples", color=FG_COLOR, fontsize=10)
        self.ax.tick_params(colors=FG_COLOR, labelsize=8)
        self.ax.grid(True, color=GRID_COLOR, alpha=0.5, linestyle="--")
        for spine in self.ax.spines.values():
            spine.set_color(GRID_COLOR)

        # Danger zones
        self.ax.axhspan(0, 20, alpha=0.08, color=DANGER_COLOR)
        self.ax.axhline(y=20, color=DANGER_COLOR, alpha=0.3, linestyle="--", linewidth=1)

        self.line_left, = self.ax.plot([], [], color=ACCENT_L, linewidth=1.5,
                                        label="IR Left", alpha=0.9)
        self.line_right, = self.ax.plot([], [], color=ACCENT_R, linewidth=1.5,
                                         label="IR Right", alpha=0.9)
        self.line_us, = self.ax.plot([], [], color=ACCENT_U, linewidth=2.5,
                                      label="Ultrasonic", alpha=0.9)
        self.ax.legend(loc="upper right", facecolor=CHART_BG, edgecolor=GRID_COLOR,
                       labelcolor=FG_COLOR, fontsize=9)
        self.fig.tight_layout(pad=2)

    def _start_animation(self):
        self.ani = animation.FuncAnimation(self.fig, self._update_chart,
                                           interval=100, blit=False,
                                           cache_frame_data=False)

    def _update_chart(self, frame):
        # IR distance conversion
        left_v = adc_to_voltage(self.ir_left)
        right_v = adc_to_voltage(self.ir_right)
        left_dist = voltage_to_distance_cm(left_v)
        right_dist = voltage_to_distance_cm(right_v)
        us_dist = float(self.us_dist)

        self.left_history.append(left_dist)
        self.right_history.append(right_dist)
        self.us_history.append(us_dist)

        x = list(range(HISTORY_SIZE))
        self.line_left.set_data(x, list(self.left_history))
        self.line_right.set_data(x, list(self.right_history))
        self.line_us.set_data(x, list(self.us_history))

        # Update left panel
        self.lbl_left_adc.configure(text=str(self.ir_left))
        self.lbl_left_volt.configure(text=f"{left_v:.3f} V")
        self.lbl_left_dist.configure(text=f"{left_dist:.1f} cm")
        self._draw_gauge(self.left_gauge, left_dist, 80, ACCENT_L)

        # Update right panel
        self.lbl_right_adc.configure(text=str(self.ir_right))
        self.lbl_right_volt.configure(text=f"{right_v:.3f} V")
        self.lbl_right_dist.configure(text=f"{right_dist:.1f} cm")
        self._draw_gauge(self.right_gauge, right_dist, 80, ACCENT_R)

        # Update car visualization
        self._draw_car(left_dist, right_dist, us_dist)

        self.canvas.draw_idle()
        return [self.line_left, self.line_right, self.line_us]

    def _draw_gauge(self, canvas, dist, max_dist, color):
        canvas.delete("all")
        w = canvas.winfo_width()
        h = canvas.winfo_height()
        if w <= 1:
            return

        ratio = min(dist / max_dist, 1.0)
        bar_w = int(w * ratio)

        if dist < 20:
            bar_color = DANGER_COLOR
        elif dist < 40:
            bar_color = WARN_COLOR
        else:
            bar_color = color

        canvas.create_rectangle(0, 0, w, h, fill=GRID_COLOR, outline="")
        if bar_w > 0:
            canvas.create_rectangle(0, 0, bar_w, h, fill=bar_color, outline="")

    def _draw_car(self, left_dist, right_dist, us_dist):
        c = self.car_canvas
        c.delete("all")
        w = c.winfo_width()
        h = c.winfo_height()
        if w <= 1:
            return

        cx, cy = w // 2, h // 2 + 15

        # Car body
        car_w, car_h = 70, 100
        c.create_rectangle(cx - car_w // 2, cy - car_h // 2,
                           cx + car_w // 2, cy + car_h // 2,
                           fill="#45475a", outline="#585b70", width=2)
        c.create_text(cx, cy + 5, text="TC237", fill=FG_COLOR,
                      font=("Consolas", 10, "bold"))

        # Wheels
        for dy in [-35, 35]:
            c.create_rectangle(cx - car_w // 2 - 8, cy + dy - 12,
                               cx - car_w // 2, cy + dy + 12,
                               fill="#6c7086", outline="")
            c.create_rectangle(cx + car_w // 2, cy + dy - 12,
                               cx + car_w // 2 + 8, cy + dy + 12,
                               fill="#6c7086", outline="")

        # --- Ultrasonic sensor (FRONT) ---
        us_len = max(15, min(140, us_dist * 1.0))
        if us_dist < 20:
            us_color = DANGER_COLOR
        elif us_dist < 50:
            us_color = WARN_COLOR
        else:
            us_color = ACCENT_U

        # Ultrasonic cone
        front_y = cy - car_h // 2
        cone_w = 40
        c.create_polygon(
            cx - 15, front_y,
            cx + 15, front_y,
            cx + cone_w, front_y - us_len,
            cx - cone_w, front_y - us_len,
            fill="", outline=us_color, width=2
        )
        # Fill cone with transparency effect
        for i in range(3):
            alpha_offset = i * us_len // 4
            c.create_line(cx - 15 - alpha_offset // 2, front_y - alpha_offset,
                          cx + 15 + alpha_offset // 2, front_y - alpha_offset,
                          fill=us_color, width=1, dash=(4, 4))

        # Ultrasonic sensor housing
        c.create_rectangle(cx - 18, front_y - 5, cx + 18, front_y + 2,
                           fill="#585b70", outline=us_color, width=1)

        # Distance text
        c.create_text(cx, front_y - us_len - 15,
                      text=f"{us_dist:.0f} cm", fill=us_color,
                      font=("Consolas", 14, "bold"))
        c.create_text(cx, front_y - us_len - 32,
                      text="ULTRASONIC", fill=us_color,
                      font=("Segoe UI", 8))

        # --- Left IR sensor beam ---
        left_len = max(10, min(120, left_dist * 1.5))
        left_color = DANGER_COLOR if left_dist < 20 else (
            WARN_COLOR if left_dist < 40 else ACCENT_L)
        sensor_y = cy - 15
        c.create_line(cx - car_w // 2 - 8, sensor_y,
                      cx - car_w // 2 - 8 - left_len, sensor_y - 15,
                      fill=left_color, width=2, arrow=tk.LAST)
        c.create_line(cx - car_w // 2 - 8, sensor_y,
                      cx - car_w // 2 - 8 - left_len, sensor_y + 15,
                      fill=left_color, width=2, arrow=tk.LAST)
        c.create_text(cx - car_w // 2 - 8 - left_len // 2, sensor_y - 28,
                      text=f"{left_dist:.0f}cm", fill=left_color,
                      font=("Consolas", 11, "bold"))

        # --- Right IR sensor beam ---
        right_len = max(10, min(120, right_dist * 1.5))
        right_color = DANGER_COLOR if right_dist < 20 else (
            WARN_COLOR if right_dist < 40 else ACCENT_R)
        c.create_line(cx + car_w // 2 + 8, sensor_y,
                      cx + car_w // 2 + 8 + right_len, sensor_y - 15,
                      fill=right_color, width=2, arrow=tk.LAST)
        c.create_line(cx + car_w // 2 + 8, sensor_y,
                      cx + car_w // 2 + 8 + right_len, sensor_y + 15,
                      fill=right_color, width=2, arrow=tk.LAST)
        c.create_text(cx + car_w // 2 + 8 + right_len // 2, sensor_y - 28,
                      text=f"{right_dist:.0f}cm", fill=right_color,
                      font=("Consolas", 11, "bold"))

        # FRONT label
        c.create_text(cx, cy - car_h // 2 - 8, text="FRONT",
                      fill="#6c7086", font=("Segoe UI", 8))

    # ======================== Serial ========================
    def _refresh_ports(self):
        ports = serial.tools.list_ports.comports()
        port_list = [f"{p.device} - {p.description}" for p in ports]
        self.combo_port["values"] = port_list
        if port_list:
            for i, desc in enumerate(port_list):
                if "PL2303" in desc or "Prolific" in desc:
                    self.combo_port.current(i)
                    return
            self.combo_port.current(0)

    def _toggle_connect(self):
        if self.running:
            self._disconnect()
        else:
            self._connect()

    def _connect(self):
        sel = self.combo_port.get()
        if not sel:
            messagebox.showwarning("Warning", "Select a COM port first.")
            return
        port_name = sel.split(" - ")[0].strip()
        try:
            self.serial_port = serial.Serial(port_name, BAUD_RATE, timeout=0.1)
            self.running = True
            self.btn_connect.configure(text="Disconnect")
            self.status_var.set(f"Connected: {port_name}")
            self.read_thread = threading.Thread(target=self._read_serial, daemon=True)
            self.read_thread.start()
        except Exception as e:
            messagebox.showerror("Error", f"Cannot open {port_name}\n{e}")

    def _disconnect(self):
        self.running = False
        if self.serial_port and self.serial_port.is_open:
            self.serial_port.close()
        self.btn_connect.configure(text="Connect")
        self.status_var.set("Disconnected")

    def _read_serial(self):
        buffer = ""
        while self.running:
            try:
                if self.serial_port and self.serial_port.in_waiting:
                    raw = self.serial_port.read(self.serial_port.in_waiting)
                    buffer += raw.decode("ascii", errors="ignore")

                    while "\n" in buffer:
                        line, buffer = buffer.split("\n", 1)
                        line = line.strip()
                        # Parse "L:xxxx,R:xxxx,U:xxx"
                        if line.startswith("L:") and ",R:" in line and ",U:" in line:
                            try:
                                parts = line.split(",")
                                self.ir_left = int(parts[0][2:])
                                self.ir_right = int(parts[1][2:])
                                self.us_dist = int(parts[2][2:])
                            except (ValueError, IndexError):
                                pass
                else:
                    time.sleep(0.01)
            except Exception:
                break

    def on_close(self):
        self.running = False
        if self.serial_port and self.serial_port.is_open:
            self.serial_port.close()
        self.root.destroy()


def main():
    root = tk.Tk()
    app = SensorMonitorApp(root)
    root.protocol("WM_DELETE_WINDOW", app.on_close)
    root.mainloop()


if __name__ == "__main__":
    main()
