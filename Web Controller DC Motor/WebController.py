import network
import socket
import machine
import time
from machine import Pin, PWM

# --- Wi-Fi Access Point Setup ---
SSID = 'hello'
PASSWORD = 'esp32password'

ap = network.WLAN(network.AP_IF)
ap.active(True)
ap.config(essid=SSID, password=PASSWORD,
          authmode=network.AUTH_WPA_WPA2_PSK)

while not ap.active():
    time.sleep(1)

print("Access Point active")
print("IP address:", ap.ifconfig()[0])

# --- Hardware Setup ---
led = Pin(2, Pin.OUT)
motor = PWM(Pin(5), freq=1000)
motor.duty(0)

motor_on = False
motor_power = 0

# --- HTML Page ---
def webpage(led_state, motor_state, power):
    return f"""<!DOCTYPE html>
<html>
<head>
<title>ESP32 Control</title>
</head>
<body>
<h2>ESP32 Web Controller</h2>

<p>LED is <strong>{'ON' if led_state else 'OFF'}</strong></p>
<a href="/ledOn"><button>Turn LED ON</button></a>
<a href="/ledOff"><button>Turn LED OFF</button></a>

<p>Motor is <strong>{'ON' if motor_state else 'OFF'}</strong></p>
<a href="/motorOn"><button>Motor ON</button></a>
<a href="/motorOff"><button>Motor OFF</button></a>

<p>Motor Power: <strong>{power}%</strong></p>
<form action="/" method="get">
<input type="range" name="power" min="0" max="100"
value="{power}" oninput="this.nextElementSibling.value = this.value">
<output>{power}</output> %
<input type="submit" value="Set Power">
</form>
</body>
</html>"""

# --- Web Server ---
addr = socket.getaddrinfo('0.0.0.0', 80)[0][-1]
s = socket.socket()
s.bind(addr)
s.listen(1)
print("Web server running at:", ap.ifconfig()[0])

while True:
    cl, addr = s.accept()
    print("Client connected from", addr)
    request = cl.recv(1024).decode()
    
    # --- LED Control ---
    if "/ledOn" in request:
        led.value(1)
    elif "/ledOff" in request:
        led.value(0)
    
    # --- Motor ON/OFF ---
    if "/motorOn" in request:
        motor_on = True
    elif "/motorOff" in request:
        motor_on = False
    
    # --- Motor Power Control ---
    if "power=" in request:
        try:
            power_str = request.split('power=')[1].split()[0]
            motor_power = max(0, min(100, int(power_str)))
        except:
            pass
    
    # --- Apply Motor Settings ---
    if motor_on:
        motor.duty(int(motor_power * 1023 / 100))  # Scale 0-100 to 0-1023
    else:
        motor.duty(0)
    
    # --- Send Webpage ---
    response = webpage(led.value(), motor_on, motor_power)
    cl.send(f"HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n")
    cl.send(response)
    cl.close()