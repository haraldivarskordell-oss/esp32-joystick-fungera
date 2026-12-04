# ESP32 clock simulator

This Wokwi project includes Sunrise, Night, Sunset, Snake, and Distance. The simulated ILI9341 displays the original 128×96 layout at 2× scale. Each update is drawn in memory, and clock ticks send only the clock strip.

## Wokwi in the browser

1. Open a [new ESP32 Wokwi project](https://wokwi.com/projects/new/esp32).
2. Paste [wokwi-esp32-clock.ino](wokwi-esp32-clock.ino) into the `sketch.ino` tab and [diagram.json](diagram.json) into the `diagram.json` tab.
3. In Library Manager, add **Adafruit GFX Library**, **Adafruit ILI9341**, and **Adafruit BusIO**. You can also use [libraries.txt](libraries.txt).
4. Start the simulation.

## Wokwi in VS Code

With the ESP32 Arduino core, Arduino CLI, and Wokwi extension installed, open this folder in VS Code and run these commands from its terminal.

```sh
arduino-cli lib install "Adafruit GFX Library@1.12.5" "Adafruit ILI9341@1.6.3" "Adafruit BusIO@1.17.4"
arduino-cli compile --fqbn esp32:esp32:esp32 --output-dir build .
```

Choose **Wokwi: Start Simulator** in the Command Palette.

## Controls

- Focus the joystick. Use **Left/Right** to change pages, releasing the key between moves.
- On a clock page, **Space** enters time setting, switches from hours to minutes, then saves. **Left/Right** adjusts the active field.
- On Snake, **Space** starts or restarts the game. Use all four arrow keys during play. **Left/Right** changes pages at the Snake menu or after game over.
- On Distance, **Space** toggles the buzzer. Click the HC-SR04 and move its slider. Sound is enabled for readings from 2 to 100 cm when the buzzer setting is on.
- Press the blue **Sleep / Wake** button to blank the display. Press it again to wake.

The diagram is for simulation. A physical 5 V HC-SR04 needs its Echo signal reduced to 3.3 V before connecting to an ESP32.
