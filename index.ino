#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "vivo Y36";
const char* password = "123456789";

WebServer server(80);

// Motor Pins
#define IN1 26
#define IN2 27
#define IN3 14
#define IN4 25
#define ENA 33
#define ENB 32

// Ultrasonic Pins
#define TRIG 12
#define ECHO 13

int speedValue = 180;


// -------- Ultrasonic Distance Function --------
long getDistance() {

  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH);
  long distance = duration * 0.034 / 2;

  return distance;
}


// -------- Motor Functions --------
void stopMotors() {
  ledcWrite(0, 0);
  ledcWrite(1, 0);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

void forward() {

  long distance = getDistance();

  if(distance < 20){
    Serial.println("Obstacle detected!");
    stopMotors();
    return;
  }

  ledcWrite(0, speedValue);
  ledcWrite(1, speedValue);

  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}

void backward() {

  ledcWrite(0, speedValue);
  ledcWrite(1, speedValue);

  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void left90() {

  ledcWrite(0, speedValue);
  ledcWrite(1, speedValue);

  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);

  delay(350);
  stopMotors();
}

void right90() {

  ledcWrite(0, speedValue);
  ledcWrite(1, speedValue);

  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);

  delay(350);
  stopMotors();
}


// -------- Web Page --------
void handleRoot() {

String page = R"rawliteral(

<!DOCTYPE html>
<html>
<head>
<title>ESP32 Robot</title>

<style>
body{
font-family:Arial;
text-align:center;
background:#f2f2f2;
}

button{
width:120px;
height:60px;
font-size:18px;
margin:8px;
border-radius:10px;
border:none;
background:#4CAF50;
color:white;
}

button:hover{
background:#45a049;
}
</style>

</head>

<body>

<h2>ESP32 WiFi Robot</h2>

<button onclick="sendCmd('F')">Forward</button><br>

<button onclick="sendCmd('L')">Left</button>
<button onclick="sendCmd('S')">Stop</button>
<button onclick="sendCmd('R')">Right</button><br>

<button onclick="sendCmd('B')">Backward</button>

<br><br>

<h3>Speed</h3>

<button onclick="sendCmd('1')">Slow</button>
<button onclick="sendCmd('2')">Medium</button>
<button onclick="sendCmd('3')">Fast</button>

<br><br>

<h3>Voice Control</h3>

<button onclick="startVoice()">🎤 Speak</button>

<p id="result"></p>

<script>

function sendCmd(cmd){

fetch("/"+cmd);

if(cmd=="F") speak("Moving Forward");
if(cmd=="B") speak("Moving Backward");
if(cmd=="L") speak("Turning Left");
if(cmd=="R") speak("Turning Right");
if(cmd=="S") speak("Stopping");

}

function speak(text){

var speech = new SpeechSynthesisUtterance();
speech.text = text;
speech.lang="en-US";

window.speechSynthesis.speak(speech);

}


// -------- Ask Microphone Permission --------

async function requestMicPermission(){

try{

await navigator.mediaDevices.getUserMedia({ audio: true });
console.log("Microphone permission granted");

}catch(err){

alert("Microphone permission is required for voice control");

}

}


// -------- Voice Recognition --------

async function startVoice(){

await requestMicPermission();

var recognition = new(window.SpeechRecognition || window.webkitSpeechRecognition)();

recognition.lang="en-US";

recognition.onresult=function(event){

var command = event.results[0][0].transcript;

document.getElementById("result").innerHTML = command;

command = command.toLowerCase();

if(command.includes("forward")) sendCmd("F");
else if(command.includes("back")) sendCmd("B");
else if(command.includes("left")) sendCmd("L");
else if(command.includes("right")) sendCmd("R");
else if(command.includes("stop")) sendCmd("S");

}

recognition.start();

}

</script>

</body>
</html>

)rawliteral";

server.send(200,"text/html",page);

}


// -------- Setup --------
void setup() {

Serial.begin(115200);

pinMode(IN1,OUTPUT);
pinMode(IN2,OUTPUT);
pinMode(IN3,OUTPUT);
pinMode(IN4,OUTPUT);

pinMode(TRIG,OUTPUT);
pinMode(ECHO,INPUT);

ledcSetup(0,1000,8);
ledcAttachPin(ENA,0);

ledcSetup(1,1000,8);
ledcAttachPin(ENB,1);

stopMotors();

WiFi.begin(ssid,password);

Serial.print("Connecting");

while(WiFi.status()!=WL_CONNECTED){

delay(500);
Serial.print(".");

}

Serial.println("\nConnected!");
Serial.print("IP Address: ");
Serial.println(WiFi.localIP());


server.on("/",handleRoot);

server.on("/F",[]{ forward(); server.send(200,"text/plain","OK"); });
server.on("/B",[]{ backward(); server.send(200,"text/plain","OK"); });
server.on("/L",[]{ left90(); server.send(200,"text/plain","OK"); });
server.on("/R",[]{ right90(); server.send(200,"text/plain","OK"); });
server.on("/S",[]{ stopMotors(); server.send(200,"text/plain","OK"); });

server.on("/1",[]{ speedValue=100; server.send(200,"text/plain","OK"); });
server.on("/2",[]{ speedValue=180; server.send(200,"text/plain","OK"); });
server.on("/3",[]{ speedValue=255; server.send(200,"text/plain","OK"); });

server.begin();

}


// -------- Loop --------
void loop(){

server.handleClient();

}