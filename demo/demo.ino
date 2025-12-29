#include <WiFiNINA_Generic.h>
#include <Arduino_LSM6DSOX.h>

char ssid[] = "YOUR_SSID";
char pass[] = "YOUR_PASSWORD";

WiFiServer server(80);

void setup() {
  Serial.begin(115200);
  unsigned long start = millis();
  while (!Serial && millis() - start < 3000);

  Serial.println("Starting IMU Webserver...");

  // Start IMU
  if (!IMU.begin()) {
    Serial.println("Failed to initialize IMU!");
    while (1);
  }
  Serial.println("IMU initialized.");

  // Connect WiFi
  Serial.print("Connecting to WiFi");
  int status = WiFi.begin(ssid, pass);
  while (status != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
    status = WiFi.status();
  }

  Serial.println("\nConnected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  server.begin();
}

void sendWebpage(WiFiClient &client) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close");
  client.println();
  client.println("<!DOCTYPE html><html><head><meta charset='UTF-8'>");
  client.println("<title>RP2040 IMU Dashboard</title>");
  client.println("<style>body{font-family:sans-serif;} .v{font-size:1.2em;}</style>");
  client.println("</head><body>");
  client.println("<h2>Arduino Nano RP2040 IMU</h2>");
  client.println("<div class='v'>Accelerometer: <span id='acc'></span></div>");
  client.println("<div class='v'>Gyroscope: <span id='gyro'></span></div>");

  client.println("<script>");
  client.println("async function update(){");
  client.println(" let r = await fetch('/imu');");
  client.println(" let d = await r.json();");
  client.println(" document.getElementById('acc').textContent = `X: ${d.ax.toFixed(2)}, Y: ${d.ay.toFixed(2)}, Z: ${d.az.toFixed(2)}`;");
  client.println(" document.getElementById('gyro').textContent = `X: ${d.gx.toFixed(2)}, Y: ${d.gy.toFixed(2)}, Z: ${d.gz.toFixed(2)}`;");
  client.println("}");
  client.println("setInterval(update, 200); update();");
  client.println("</script>");

  client.println("</body></html>");
}

void sendIMUJson(WiFiClient &client) {
  float ax, ay, az;
  float gx, gy, gz;

  IMU.readAcceleration(ax, ay, az);
  IMU.readGyroscope(gx, gy, gz);

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: application/json");
  client.println("Connection: close");
  client.println();

  client.print("{\"ax\":"); client.print(ax);
  client.print(",\"ay\":"); client.print(ay);
  client.print(",\"az\":"); client.print(az);
  client.print(",\"gx\":"); client.print(gx);
  client.print(",\"gy\":"); client.print(gy);
  client.print(",\"gz\":"); client.print(gz);
  client.println("}");
}

void loop() {
  WiFiClient client = server.available();
  if (!client) return;

  while (!client.available()) delay(1);

  String req = client.readStringUntil('\r');
  client.readStringUntil('\n');

  if (req.indexOf("GET /imu") >= 0) {
    sendIMUJson(client);
  } else {
    sendWebpage(client);
  }

  delay(1);
  client.stop();
}
