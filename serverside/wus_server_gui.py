##
from wus_server import WUS_Server
import tkinter as tk
import tkinter.scrolledtext as scrolledtext
from tkinter import ttk
import traceback
import asyncio
from math import floor
from async_tkinter_loop import async_handler, async_mainloop

PULSE_COUNT = 0 # Default to continuous stims
TUKEY32 = [3.80602, 14.6447, 30.8658, 50,      69.1342, 85.3553,    96.194,     100,
           100,     100,     100,     100,     100,     100,        100,        100,
           100,     100,     100,     100,     100,     100,        100,        100,
           96.194,  85.3553, 69.1342, 50,      30.8658, 14.6447,    3.80602,    0]

##
async def setup_gui(root, server):
    # Window configuration
    bgcolor = "#E2E2E2"
    root.title("WUS Server")
    root.geometry('700x800')
    root["bg"] = bgcolor
    root.resizable(False, False)
    root.grid()
    root.grid_rowconfigure(index=6, weight=1)
    root.grid_columnconfigure(index=[0, 2], weight=1)
    root.grid_columnconfigure(index=[1, 3], weight=2)

    # Defaults and validation functions
    grid_defaults = {
        "padx": 10,
        "pady": 10,
        "sticky": "nsew"
    }

    def vint(P:str):
        if P == "": return True
        try:
            return int(P) >= 0
        except ValueError:
            return False
    validate_int = {
        "validate": "key",
        "validatecommand": (root.register(vint), '%P')
    }

    def vfloat(P:str):
        if P in ("", "."): return True
        try:
            return float(P) >= 0
        except ValueError:
            return False
    validate_float = {
        "validate": "key",
        "validatecommand": (root.register(vfloat), '%P')
    }

    def vpct(P:str):
        if P in ("", "."): return True
        try:
            return 0 <= float(P) <= 100
        except ValueError:
            return False
    validate_pct = {
        "validate": "key",
        "validatecommand": (root.register(vpct), '%P')
    }

    # Set up user-controlled variables
    freq_val = tk.DoubleVar(root, value=0)
    nstim_val = tk.IntVar(root, value=0)
    prf_val = tk.DoubleVar(root, value=0)
    dc_val = tk.DoubleVar(root, value=0)
    stimpd_val = tk.DoubleVar(root, value=0)
    tstim_val = tk.DoubleVar(root, value=0)

    # Set up derived variables
    timeout_val = tk.DoubleVar(root, value=0)
    def timeout_update(*args):
        timeout_val.set(stimpd_val.get() * nstim_val.get())
    timeout_val.trace_add("read", timeout_update)

    # Set up user entry field elements
    freq_field = tk.Entry(root, textvariable=freq_val, justify="center", **validate_float)
    freq_field.grid(row=1, column=0, columnspan=3, **grid_defaults)

    nstim_field = tk.Spinbox(root, textvariable=nstim_val, justify="center", **validate_int, 
                                from_=0, to=100, increment=1, format="%0.0f")
    nstim_field.grid(row=4, column=0, columnspan=3, **grid_defaults)

    prf_field = tk.Entry(root, textvariable=prf_val, justify="center", **validate_float)
    prf_field.grid(row=2, column=0, **grid_defaults)

    dc_field = tk.Entry(root, textvariable=dc_val, justify="center", **validate_pct)
    dc_field.grid(row=2, column=2, **grid_defaults)

    stimpd_field = tk.Entry(root, textvariable=stimpd_val, justify="center", **validate_float)
    stimpd_field.grid(row=3, column=0, **grid_defaults)

    tstim_field = tk.Entry(root, textvariable=tstim_val, justify="center", **validate_float)
    tstim_field.grid(row=3, column=2, **grid_defaults)

    tk.Label(root, text="Logs", font=("Arial", 10, "underline"), anchor="s", bg=bgcolor).grid(row=5, column=0, columnspan=4, padx=10, sticky="s")
    log_wdw = scrolledtext.ScrolledText(root, bg=bgcolor, wrap="word", font=("Arial", 10), borderwidth=1, tabs=(".5c, 1c"))
    log_wdw.grid(row=6, columnspan=4, **grid_defaults)
    log_wdw.tag_config("error", font=("Arial", 10, "bold"), foreground="red")

    def log(text:str, tag=""):
        log_wdw["state"] = "normal"
        log_wdw.insert(tk.END, text + "\n", tag)
        log_wdw.see(tk.END)
        log_wdw["state"] = "disabled"
    def logerror(text:str): log(text, tag="error")

    progress_bar = ttk.Progressbar(root, orient="horizontal", mode="determinate", value=0)
    progress_bar.grid(row=8, columnspan=4, **grid_defaults)

    # Initialize button elements
    connect_btn = tk.Button(root, text="Connect", fg="green") 
    connect_btn.grid(row=0, columnspan=4, **grid_defaults)

    freq_btn = tk.Button(root, text="set center freq. (MHz)")
    freq_btn.grid(row=1, column=3, **grid_defaults)

    nstim_btn = tk.Button(root, text="set stim count")
    nstim_btn.grid(row=4, column=3, **grid_defaults)

    prf_btn = tk.Button(root, text="set PRF (Hz)")
    prf_btn.grid(row=2, column=1, **grid_defaults)

    dc_btn = tk.Button(root, text="set burst DC (%)")
    dc_btn.grid(row=2, column=3, **grid_defaults)

    stimpd_btn = tk.Button(root, text="set stim period (s)")
    stimpd_btn.grid(row=3, column=1, **grid_defaults)

    tstim_btn = tk.Button(root, text="set stim on-time (s)")
    tstim_btn.grid(row=3, column=3, **grid_defaults)

    run_btn = tk.Button(root, text="Run stimulation", fg="green", state="disabled")
    run_btn.grid(row=7, columnspan=4, **grid_defaults)

    # Set up enable/disable logic
    is_connected = tk.BooleanVar(root, value=False)
    is_bursting = tk.BooleanVar(root, value=False)
    conditional_elements = (
        freq_field, nstim_field, prf_field, dc_field, stimpd_field, tstim_field,
        freq_btn, nstim_btn, prf_btn, dc_btn, stimpd_btn, tstim_btn
    )

    # Fetch settings from device
    async def fetch_settings():
        log("Fetching device settings")
        settings = await server.get_mutable_settings()
        timeout_s = settings["timeout_ms"] / 1e3
        freq_mhz = settings["frequency_hz"] / 1e6
        prf_hz = 1e6 / settings["burst_period_us"]
        dc = settings["burst_dc"]
        stim_period_s = settings["stim_period_us"] / 1e6
        stim_ontime_s = settings["stim_dc"] / 100 * stim_period_s

        freq_val.set(freq_mhz)
        nstim_val.set(floor(timeout_s / stim_period_s))
        prf_val.set(prf_hz)
        dc_val.set(dc)
        stimpd_val.set(stim_period_s)
        tstim_val.set(stim_ontime_s)


    def state_change_callback(*args):
        state = "normal" if (is_connected.get() and not is_bursting.get()) else "disabled"
        for el in conditional_elements:
            el["state"] = state
    state_change_callback() # Initialization to disabled
    global conn_trace_id
    conn_trace_id = is_connected.trace_add("write", state_change_callback)

    # Disconnect handler
    global disconnect_intended
    disconnect_intended = False
    @async_handler
    async def disconnect_callback(client):
        try:
            global disconnect_intended
            if disconnect_intended:
                log("Disconnected!")
            else:
                logerror("Device lost connection")
                await client.disconnect()
            await asyncio.sleep(2.0)
            connect_btn["text"] = "Connect"
            connect_btn["fg"] = "green"
            is_connected.set(False)
            run_btn["state"] = "disabled"
        except tk.TclError:
            pass

    async def set_defaults():
        await server.set_pulse_count(PULSE_COUNT)
        await server.set_dc_sequence(TUKEY32)

    # Attach button logic
    def onclick(f):
        @async_handler
        async def callback_fcn():
            try: await f()
            except Exception as e:
                logerror(str(e))
        return callback_fcn

    @onclick
    async def change_connect_state():
        global disconnect_intended
        is_bursting.set(False)
        run_btn["fg"] = "green"
        run_btn["text"] = "Run stimulation"

        if not is_connected.get():
            connect_btn["text"] = "Connecting..."
            try:
                await server.connect(timeout=10.0, disconnected_callback=disconnect_callback)
                
            except:
                connect_btn["text"] = "Connect"
                raise

            log(f"Connected to {server.address}")
            await set_defaults()
            await fetch_settings()
            connect_btn["fg"] = "red"
            connect_btn["text"] = "Disconnect"
            is_connected.set(True)
            run_btn["state"] = "normal"
            disconnect_intended = False
            

        else:
            disconnect_intended = True
            await server.disconnect()
            await asyncio.sleep(2.0)
            disconnect_intended = False
            connect_btn["fg"] = "green"
    connect_btn["command"] = change_connect_state

    @onclick
    async def set_freq():
        freq = freq_val.get()
        await server.set_frequency_hz(freq * 1e6)
        log(f"Frequency: {freq:.6g} MHz")
    freq_btn["command"] = set_freq

    @onclick
    async def set_prf():
        prf = prf_val.get()
        burst_pd_us = round(1e6 / prf)
        await server.set_burst_period_us(burst_pd_us)
        log(f"PRF: {prf:.6g} Hz (burst period = {burst_pd_us / 1.0e3:.6g} ms)")
    prf_btn["command"] = set_prf

    @onclick
    async def set_dc():
        dc = dc_val.get()
        await server.set_burst_dc(dc)
        log(f"Burst DC: {dc:.6g} %")
    dc_btn["command"] = set_dc

    @onclick
    async def set_stim_pd():
        stimpd = stimpd_val.get()
        nstims = nstim_val.get()
        await server.set_stim_period_us(stimpd * 1e6)
        log(f"Stim period: {stimpd:.6g} s")
        timeout = timeout_val.get()
        await server.set_timeout_ms(timeout * 1e3)
        log(f"\tTimeout: {timeout:.6g} s (for {nstims} stims)")
    stimpd_btn["command"] = set_stim_pd

    @onclick
    async def set_tstim():
        stimpd = stimpd_val.get()
        tstim = tstim_val.get()
        assert tstim < stimpd, "Stim on-time must be less than or equal to the stim period"
        stimdc = tstim / stimpd * 100
        await server.set_stim_dc(stimdc)
        log(f"Stim on-time: {tstim:.6g} s (stim DC = {stimdc:.6g} %)")
    tstim_btn["command"] = set_tstim

    @onclick
    async def set_nstim():
        nstims = nstim_val.get()
        timeout = timeout_val.get()
        await server.set_timeout_ms(timeout * 1e3)
        log(f"Stim count: {nstims} (timeout = {timeout:.6g} s)")
    nstim_btn["command"] = set_nstim

    @async_handler
    async def timeout_callback():
        global timeout_event, progress_event
        await server.stop()
        timeout_event = None
        change_burst_state()

    def update_progress():
        global progress_event
        progress_bar.step(250)
        progress_event = root.after(250, update_progress)

    def log_stim(stims_passed = 0):
        global stim_event
        total_stims = nstim_val.get()
        stims_passed += 1
        log(f"\tStim {stims_passed} / {total_stims}")

        stim_dur_ms = round(stimpd_val.get() * 1e3)
        if stims_passed < total_stims:
            stim_event = root.after(stim_dur_ms, log_stim, stims_passed)

    async def begin_stim():
        global timeout_event, stims_passed
        await server.start()
        timeout_ms = round(timeout_val.get() * 1e3)
        timeout_event = root.after(timeout_ms, timeout_callback)
        
        progress_bar["maximum"] = timeout_ms
        progress_bar["value"] = 0
        root.after(250, update_progress)
        log_stim()

    async def end_stim():
        global timeout_event, progress_event, stim_event
        await server.stop()
        if timeout_event is not None: 
            root.after_cancel(timeout_event)
            log("Stimulation aborted")
            timeout_event = None
        else:
            log("Stimulation completed")

        if progress_event is not None:
            root.after_cancel(progress_event)
            progress_event = None
        progress_bar["value"] = 0

        if stim_event is not None:
            root.after_cancel(stim_event)
            stim_event = None
        

    @onclick
    async def change_burst_state():
        if not is_bursting.get():
            run_btn["fg"] = "red"
            run_btn["text"] = "Abort stimulation"
            is_bursting.set(True)
            log("\nRunning stimulation")
            await begin_stim()
            
        else:
            run_btn["fg"] = "green"
            run_btn["text"] = "Run stimulation"
            is_bursting.set(False)
            await end_stim()
            
        state_change_callback()
    run_btn["command"] = change_burst_state


    # Intercept exceptions and log to window
    default_exception_handler = root.report_callback_exception
    def exception_interceptor(*args): 
        try:
            logerror("".join(traceback.format_exception(*args)))
        finally:
            default_exception_handler(*args)
    root.report_callback_exception = exception_interceptor


def main():
    root = tk.Tk()
    server = WUS_Server()
    try:
        asyncio.run(setup_gui(root, server))
        async_mainloop(root)

    except KeyboardInterrupt:
        pass

    # Ensure clean disconnect on crash    
    finally:
        asyncio.run(server.disconnect())

if __name__ == "__main__":
    main()

