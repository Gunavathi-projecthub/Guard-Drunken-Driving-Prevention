#include <WiFi.h>
#include <WebServer.h>

const char* ssid="sri";
const char* password="098765432";

WebServer server(80);

#define MQ3 34
#define RELAY 23
#define BUZZER 25
#define GREEN 26
#define RED 27

int detectThreshold=2300;
int safeThreshold=1800;

bool alcoholDetected=false;
bool engineRunning=false;

unsigned long lastChange=0;
unsigned long debounceTime=3000;


/* Average sensor reading */
int readAlcohol()
{
long total=0;

for(int i=0;i<20;i++)
{
total+=analogRead(MQ3);
delay(10);
}

return total/20;
}


/* Engine control */
void engineON()
{
digitalWrite(RELAY,LOW); // change if relay opposite
}

void engineOFF()
{
digitalWrite(RELAY,HIGH);
}


/* Alert only */
void warningON()
{
digitalWrite(BUZZER,HIGH);
digitalWrite(RED,HIGH);
digitalWrite(GREEN,LOW);
}

void warningOFF()
{
digitalWrite(BUZZER,LOW);
digitalWrite(RED,LOW);
digitalWrite(GREEN,HIGH);
}


/* -------- Web Page -------- */
void homePage()
{
String alcoholStatus;
String engineStatus;
String color;

if(alcoholDetected)
{
alcoholStatus="ALCOHOL ALERT";
color="red";
}
else
{
alcoholStatus="SAFE";
color="green";
}

if(engineRunning)
engineStatus="RUNNING";
else
engineStatus="OFF";

String page=
"<html><head>"
"<meta http-equiv='refresh' content='2'>"
"<title>Driver Safety</title>"
"<style>"
"body{font-family:Arial;background:#eef2ff;text-align:center;}"
".card{background:white;width:370px;margin:30px auto;padding:30px;"
"border-radius:20px;box-shadow:0 0 15px gray;}"
".btn{padding:15px 25px;background:#0077ff;color:white;"
"text-decoration:none;border-radius:12px;font-size:20px;}"
"</style>"
"</head><body>";

page+="<div class='card'>";
page+="<h1>Driver Alcohol Monitor</h1>";

page+="<h2 style='color:"+color+";'>"+alcoholStatus+"</h2>";

page+="<h3>Engine: "+engineStatus+"</h3>";

page+="<h3>Sensor Value: "+String(readAlcohol())+"</h3>";

if(!engineRunning && !alcoholDetected)
page+="<a class='btn' href='/start'>Start Engine</a>";

if(engineRunning)
page+="<br><br><a class='btn' href='/stop'>Stop Engine</a>";

if(engineRunning && alcoholDetected)
page+="<p><b>Warning Only - Engine Continues Running</b></p>";

page+="</div></body></html>";

server.send(200,"text/html",page);
}


/* start engine only if sober */
void startEngine()
{
if(!alcoholDetected)
{
engineRunning=true;
engineON();
}

server.sendHeader("Location","/");
server.send(303);
}

void stopEngine()
{
engineRunning=false;
engineOFF();

server.sendHeader("Location","/");
server.send(303);
}


void setup()
{
Serial.begin(115200);

pinMode(RELAY,OUTPUT);
pinMode(BUZZER,OUTPUT);
pinMode(RED,OUTPUT);
pinMode(GREEN,OUTPUT);

Serial.println("Warming MQ3...");
delay(20000);

engineOFF();
warningOFF();

WiFi.begin(ssid,password);

while(WiFi.status()!=WL_CONNECTED)
{
delay(500);
Serial.print(".");
}

Serial.println();
Serial.print("Open IP: ");
Serial.println(WiFi.localIP());

server.on("/",homePage);
server.on("/start",startEngine);
server.on("/stop",stopEngine);

server.begin();
}


void loop()
{
server.handleClient();

int alcohol=readAlcohol();

Serial.println(alcohol);


/* Detect alcohol */
if(!alcoholDetected &&
alcohol>detectThreshold &&
millis()-lastChange>debounceTime)
{
alcoholDetected=true;
lastChange=millis();
warningON();

/* ONLY stop engine if vehicle not running */
if(!engineRunning)
engineOFF();
}


/* clear alert */
if(alcoholDetected &&
alcohol<safeThreshold &&
millis()-lastChange>debounceTime)
{
alcoholDetected=false;
lastChange=millis();
warningOFF();
}


/* if engine not running keep locked */
if(!engineRunning)
engineOFF();

delay(300);
}