# Simple Multitasking Kernel for Arduino

A tiny cooperative multitasking kernel for the Arduino, built around a 1 ms hardware timer interrupt. Instead of cramming everything into `loop()`, each job (blinking an LED, reading a pot, driving a buzzer, and so on) is written as its own small `void task(void)` function and registered in a task table. A timer ISR then calls those tasks on a fixed schedule, while `loop()` stays free for slower work like reading the DHT11.

This project came out of the **Crash Course Arduino and Microcontroller Development** course by Andre LaMothe on Udemy. The project is based on the course material, with a few small additions of my own.

---

## What it does

| Task | What it does |
|------|--------------|
| `Blink_Task` | Toggles an LED on pin 12 |
| `Print_Task` | Prints a "Tick Task" heartbeat message to the serial monitor roughly once per second |
| `Analog_Task` | Reads a potentiometer and prints its value about every 100 ms |
| `display_Task` | Reads an analog joystick and lights a pattern on a single-digit 7-segment display depending on direction (up, down, left, right) |
| `buzz_Task` | Reads the potentiometer and turns a buzzer on when the reading is 500 or higher |
| `Photocell_Task` | Reads a photocell (LDR) and prints a computed voltage about every 500 ms |
| `DHT_Measure` (in `loop()`) | Reads a DHT11 temperature and humidity sensor once per second and prints the result |

## How the kernel works

1. `taskList[]` is an array of function pointers (8 slots, 6 currently used). Unused slots are `NULL`.
2. `Timer1.initialize(1000)` sets up a 1 ms timer, and `Timer1.attachInterrupt(Multitasker)` makes `Multitasker()` run as the ISR on every tick.
3. `Multitasker()` runs in one of two modes, selected by the `taskMode` variable:
   - **`TASK_MODE_RUN_ALL`** (default): every active task runs on every 1 ms tick.
   - **`TASK_MODE_RUN_SINGLE`**: only one task runs per tick, round-robin, skipping empty slots. This is gentler on the CPU but each task runs less often.
4. Tasks that don't need to run every millisecond use a static counter and only do real work every N ticks (for example, `Analog_Task` acts when its counter passes 100, so about every 100 ms).

To add a new task, write a `void MyTask()` function and assign it to a free slot in `setup()`:

```cpp
taskList[6] = MyTask;
```

## Hardware

Written for an **Arduino Uno** (or compatible 5 V board with the same pin layout).

- Arduino Uno
- LED + 220-330 ohm resistor
- Potentiometer (1-100 kohm)
- Photocell (LDR) + 10 kohm resistor (optional: 0.1-1 uF capacitor to smooth the signal)
- Analog joystick module
- Active buzzer
- Single-digit 7-segment display + current-limiting resistors
- DHT11 temperature and humidity sensor (optional 10 kohm pull-up on the data pin)

### Pin map

| Component | Pin |
|-----------|-----|
| LED | D12 |
| Buzzer | D11 |
| DHT11 data | D10 |
| Potentiometer wiper | A2 |
| Photocell divider node | A3 |
| Joystick X | A1 |
| Joystick Y | A0 |
| 7-seg segment A | D5 |
| 7-seg segment B | D4 |
| 7-seg segment C | D3 |
| 7-seg segment D | D8 |
| 7-seg segment E | D2 |
| 7-seg segment F | D7 |
| 7-seg segment G | D6 |

Photocell wiring: `5V --- 10K --- (A3) --- photocell --- GND`

Remember to connect VCC and GND on the joystick, DHT11 and potentiometer.

## Libraries

Install both before compiling (Library Manager or manual install):

- [TimerOne](https://github.com/PaulStoffregen/TimerOne), for the 1 ms timer interrupt
- **DHT_Async** (the non-blocking DHT sensor library), so DHT reads don't stall the system

## Getting started

1. Wire up the hardware using the pin map above.
2. Open the sketch in the Arduino IDE and install the libraries.
3. Select your board and port, then upload.
4. Open the Serial Monitor at **115200 baud**.

You should see a stream of heartbeat, pot, photocell, joystick and DHT11 readings. Turn the pot past roughly the halfway point and the buzzer should kick in.

## Known quirks and things to improve

This is a learning project, so there are a few rough edges I'm aware of:

- **Serial printing inside the ISR.** The tasks call `Serial.print/write` from inside a timer interrupt. That works for a demo, but it's not good practice since serial output can block and slow down the tick. A better design is to set flags or buffer values in the ISR and print from `loop()`.
- **`analogRead()` in the ISR** is also slow (around 100 microseconds each), which eats into the 1 ms budget when several tasks read in the same tick.
- **`Serial.write()` with `%d`.** The joystick debug lines use `Serial.write("... %d", value)`, but `Serial.write` doesn't do printf-style formatting. Replace those with `Serial.print()` calls or `snprintf()` into `stringBuffer` and print that.
- **LED blink rate.** In run-all mode, `Blink_Task` toggles every 1 ms (about 500 Hz), so the LED looks steadily dim rather than blinking. Add a counter like the other tasks to slow it down.
- **7-segment patterns.** The comments describe the directions as digits 1-4, but the segments lit don't exactly form those digits. Worth double-checking against a segment table.
- **Task mode is fixed at runtime.** `taskMode` can be changed in code, but nothing switches it for you yet. A button or serial command would be a nice addition.
- Variables shared between the ISR and `loop()` should be declared `volatile` (only `gAnalogValue` is right now).

## Ideas for next steps

- Move all serial output out of the ISR using a flag-and-print pattern
- Use the joystick or a button to switch between `RUN_ALL` and `RUN_SINGLE`
- Show the temperature or humidity on a multi-digit display
- Add task priorities or per-task periods instead of manual counters

## Credits

- Course: *Crash Course Arduino and Microcontroller Development* by Andre LaMothe (Udemy)
- Built by Oladotun

## License

Add a license of your choice (MIT is a common pick for small learning projects).
