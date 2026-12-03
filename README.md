# CARELINK -- IoT-Based Smart Hospital Ward

CARELINK is an IoT-based hospital-ward prototype built around an LPC21xx
microcontroller and an ESP-01 Wi-Fi module. It provides cloud-based
control of ward devices and a patient-to-nurse call alert.

## Features

-   Cloud control of the bed light, fan, and night lamp.
-   Cloud control of a buzzer.
-   Patient call button with buzzer alert.
-   Nurse acknowledgement through an Adafruit IO feed.
-   16×2 LCD status messages.
-   UART communication between the LPC21xx and ESP-01.

## Hardware

-   LPC21xx microcontroller
-   ESP-01 Wi-Fi module with AT-command firmware
-   16×2 LCD
-   Relay driver circuits and suitable loads
-   Buzzer and driver circuit
-   Patient call push button
-   Regulated power supplies

## Pin Assignments

  Function                LPC21xx pin Mode
  --------------------- ------------- --------
  Bed light relay                P0.8 Output
  Fan relay                      P0.9 Output
  Night lamp relay              P0.10 Output
  Buzzer                        P0.11 Output
  Patient call button           P0.18 Input
  ESP-01                        UART0 Serial

The button is detected as active-low. LCD connections are defined in
`4_bit.h`.

## Adafruit IO Feeds

Create the following feeds using these exact keys:

  -----------------------------------------------------------------------
  Feed                    Purpose                 Values
  ----------------------- ----------------------- -----------------------
  `relay1`                Bed light               `1` ON, `0` OFF

  `relay2`                Fan                     `1` ON, `0` OFF

  `relay3`                Night lamp              `1` ON, `0` OFF

  `relay4`                Buzzer                  `1` ON, `0` OFF

  `callbutton`            Patient call status     `1` active, `0` cleared
                          (device writes)         

  `callack`               Nurse acknowledgement   `1` acknowledge
  -----------------------------------------------------------------------

## Configuration

Update the placeholders in the source code:

``` c
#define AIO_USERNAME "YOUR_USERNAME"
#define AIO_KEY "YOUR_AIO_KEY"
#define SERVER "io.adafruit.com"
```

Also replace `WIFI_NAME` and `WIFI_PASSWORD` in the `AT+CWJAP` command
with your Wi-Fi credentials. Do not publish your Adafruit IO key or
Wi-Fi password.

UART0 is configured for 9600 baud. `UART_DIVISOR` is set to `97` for the
source code's assumed 15 MHz peripheral clock; verify this against your
board clock.

## Software Dependencies

-   LPC21xx-compatible C compiler and device header (`LPC21XX.H`)
-   `4_bit.h` and its LCD driver implementation
-   `delay_millisecond.h` and its delay implementation
-   ESP-01 AT-command firmware

Add the supplied application source and all required driver files to
your embedded project.

## Operation

1.  The microcontroller initializes the LCD, I/O pins, and UART0.
2.  The ESP-01 receives AT commands and attempts to connect to the
    configured Wi-Fi network.
3.  The main loop checks the patient button and polls the four relay
    feeds.
4.  Feed values control the corresponding outputs.
5.  A patient button press activates the buzzer and writes `1` to
    `callbutton`.
6.  While a call is pending, the controller checks `callack`. A value of
    `1` clears the call, switches off the buzzer, and writes `0` to
    `callbutton`.

## Communication Note

The supplied code opens a TCP connection to `io.adafruit.com` on port
`80` and sends HTTP requests. Confirm that this is supported by your
current Adafruit IO service and ESP-01 firmware. If HTTPS/TLS is
required, the communication code must be updated accordingly.

## Safety and Limitations

-   This is an educational prototype, not a certified medical or
    patient-safety system.
-   Test using low-voltage loads first. Use suitable relay drivers,
    isolation, and protection; never connect mains loads directly to
    microcontroller pins.
-   The code uses simple response matching. A failed cloud request may
    be interpreted as a feed value of `0`, so network errors should be
    handled separately before real deployment.
-   The supplied source does not include the complete circuit diagram,
    LCD driver implementation, delay implementation, or IDE project
    settings.

## Suggested Project Structure

``` text
CARELINK/
├── README.md
├── main.c
├── 4_bit.h
├── 4_bit.c
├── delay_millisecond.h
└── delay_millisecond.c
```

Adjust filenames to match the files in your project.

------------------------------------------------------------------------

**CARELINK -- IoT-Based Smart Hospital Ward**
