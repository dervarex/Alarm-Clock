# Alarm Clock firmware

> [!IMPORTANT]
> Claude assisted with the firmware you can see here.
> PCB, soldering, wiring, checking datasheets and building it was my work,
> just to be transparent about that, I'm not good at low level C/C++.

target: ESP32-WROOM-32D devkit.

## Build & flash
(fill in 2.5ghz wifi first in include/secrets.h)
```sh
pio run -t upload
pio device monitor
```

## Web app

- With WiFi: `http://alarmclock.local` (or the IP printed on the serial monitor, if it fails to do the .local url)
- Without `secrets.h` or if WiFi fails: join the WiFi `AlarmClock-Setup`
  (password `alarmclock`), open `http://192.168.4.1`, press "Set clock to this
  phone's time"
