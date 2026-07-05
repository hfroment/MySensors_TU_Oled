
//#include <Vcc.h>
#include <dataaverage.h>

// Enable debug prints to serial monitor
//#define MY_DEBUG
// Enabled repeater feature for this node
#define MY_REPEATER_FEATURE

#define ENTREE

#if defined(ENTREE)
#define MY_NODE_ID 33 // ENTREE
#define RTC
String sketchInfo = "Entrée";
#else
#define MY_NODE_ID 199 // test
#define RTC
String sketchInfo = "TU Oled test";
#endif

#if defined(RTC)
#include <Sodaq_DS3231.h>
#endif

#include <MyConfigFlea.h>

// Enabled repeater feature for this node
#define MY_REPEATER_FEATURE

#include <MyConfig.h>
#include <MySensors.h>
#include <dht.h>
#include <DallasTemperature.h>
#include <OneWire.h>

#include <U8g2lib.h>

#ifdef U8X8_HAVE_HW_SPI
#include <SPI.h>
#endif
/*
#ifdef U8X8_HAVE_HW_I2C
#include <Wire.h>
#endif
*/

// If using software SPI (the default case):
#define OLED_MOSI   3
#define OLED_CLK   2
#define OLED_DC    10
#define OLED_CS    9
#define OLED_RESET 4

U8G2_SSD1306_128X64_NONAME_1_4W_SW_SPI display(U8G2_R0, /* clock=*/ OLED_CLK, /* data=*/ OLED_MOSI, /* cs=*/ OLED_CS, /* dc=*/ OLED_DC, /* reset=*/ OLED_RESET);

static const uint8_t ds18b20Pin = A2;
OneWire oneWire(ds18b20Pin); // Setup a oneWire instance to communicate with any OneWire devices (not just Maxim/Dallas temperature ICs)
DallasTemperature dsTemp(&oneWire); // Pass the oneWire reference to Dallas Temperature.
// arrays to hold device address
DeviceAddress deviceTemperature;

enum {
    CHILD_ID_HUM,
    CHILD_ID_TEMP,
    CHILD_ID_TEMP_DHT,
    CHILD_ID_BATTERY
};

const byte ttp223Pin = A3;

void before()
{
    display.begin();
    display.setFont(u8g2_font_ncenB24_tr);

    pinMode(ttp223Pin, INPUT);

    // Startup up the OneWire library
    dsTemp.begin();
    dsTemp.setResolution(12);

    if (!dsTemp.getAddress(deviceTemperature, 0))
    {
        //Serial.println("Unable to find address for first DS18B20");
    }
}

//bool metric = true;

void presentation()
{
    sendSketchInfo(sketchInfo.c_str(), "1.0");

    present(CHILD_ID_TEMP, S_TEMP, sketchInfo.c_str());
    present(CHILD_ID_HUM, S_HUM, sketchInfo.c_str());
    //metric = getControllerConfig().isMetric;
}

dht12 dht;

const byte interruptPin = A0;
#if defined(RTC)
bool timeReceived = false;
#endif

void setup()
{
    dsTemp.begin();
    // requestTemperatures() will not block current thread
    dsTemp.setWaitForConversion(false);

    //    printText("TU Oled", "ID = " + String(getNodeId()), "\260", "b");
    //    wait(2000);

#if defined(RTC)
    rtc.begin();
    requestTime();
#endif
}

MyMessage temperatureMsg(CHILD_ID_TEMP, V_TEMP);
MyMessage humidityMsg(CHILD_ID_HUM, V_HUM);

/*static const uint8_t iconTemperature[32]  = {0x4, 0x4,
                                             0xa, 0xa,
                                             0xa, 0xa,
                                             0xa, 0xa,
                                             0xa, 0xa,
                                             0xa, 0xa,
                                             0xa, 0xa,
                                             0xe, 0xe,
                                             0xe, 0xe,
                                             0xe, 0xe,
                                             0xe, 0xe,
                                             0xe, 0xe,
                                             0xe, 0xe,
                                             0x1f, 0x1f,
                                             0x1f, 0x1f,
                                             0xe, 0xe, };
*/
static const uint8_t iconHumidity[32] = {0x0, 0x0, 
                                         0x0,0x40,
                                         0x0,0xa0,
                                         0x1,0x10,
                                         0x1,0x10,
                                         0x0,0xe0,
                                         0x0, 0x0,
                                         0x0, 0x0,
                                         0x0, 0x0,
                                         0x4, 0x4,
                                         0xa, 0xa,
                                         0x11, 0x11,
                                         0x11, 0x11,
                                         0xe, 0xe,
                                         0x0, 0x0,
                                         0x0, 0x0}; // 8
static const uint8_t iconLink[32] = {    0b00000000, 0b00111000, 
                                         0b00000000, 0b01111100,
                                         0b00000000, 0b11101110,
                                         0b00000001, 0b11000111,
                                         0b00000000, 0b00000011,
                                         0b00000111, 0b10000111,
                                         0b00001111, 0b11001110,
                                         0b00011000, 0b01001100,
                                         0b00110010, 0b00111000,
                                         0b01110011, 0b11110000,
                                         0b11100001, 0b11100000,
                                         0b11000000, 0b00000000,
                                         0b11100011, 0b10000000,
                                         0b01110111, 0b00000000,
                                         0b00111110, 0b00000000,
                                         0b00011100, 0b00000000}; // 8

static const uint8_t iconTemperature[32] = {    
    0b00000000, 0b00000111,
    0b00000000, 0b00001001,
    0b00000000, 0b00010001,
    0b00000000, 0b00100010,
    0b00000000, 0b01010100,
    0b00000000, 0b10101000,
    0b00000001, 0b01010000,
    0b00000010, 0b10100000,
    0b00000101, 0b01000000,
    0b00111010, 0b10000000,
    0b01000101, 0b00000000,
    0b10111010, 0b00000000,
    0b10111010, 0b00000000,
    0b10111010, 0b00000000,
    0b01000010, 0b00000000,
    0b00111000, 0b00000000}; // 8

static const uint8_t cycleCountSize = 6;
DataAverage temperatureAverage(cycleCountSize);
DataAverage humidityAverage(cycleCountSize);

String ligne1;
String ligne2;
String ligne3;
bool linkOk = false;

void loop()
{
    static const long cycleMs = 60000;
    static const long preReadMs = 1000;
    static bool startup = true;
    static bool sync = false;
    static uint8_t cycleCount = 0; // compteur de cycle pour la moyenne 6 minutes
    static const long pollingCycle = 500; // ms
    static const long dureeDisplayOn = 30000; // 30s
    static long compteurDisplayOn = 0;
    static long compteurcycleMs = 0;

    bool traitement = true;
    bool afficher = false;
#if defined(RTC)
    if (timeReceived)
    {
        DateTime currentDate = rtc.now();
        if (currentDate.second() != 0)
        {
            traitement = startup;
        }
        static bool horodateRedemandee = false;
        if ((currentDate.minute() == 0) && (currentDate.second() == 15) && !horodateRedemandee)
        {
            requestTime();
            horodateRedemandee = true;
        }
        else
        {
            horodateRedemandee = false;
        }
        if (traitement || (currentDate.second() == 30))
        {
            afficher = true;
            ligne3 = String(currentDate.hour() / 10, DEC);
            ligne3 += String(currentDate.hour() % 10, DEC);
            ligne3 += String(':');
            ligne3 += String(currentDate.minute() / 10, DEC);
            ligne3 += String(currentDate.minute() % 10, DEC);
            //ligne3 += String(':');
            //ligne3 += String(currentDate.second() / 10, DEC);
            //ligne3 += String(currentDate.second() % 10, DEC);
        }

    }
    else
#endif
    {
        if (compteurcycleMs < cycleMs)
        {
            traitement = false;
        }
        else
        {
            compteurcycleMs = 0;
        }
    }

    if (traitement)
    {
        afficher = true;
        dsTemp.requestTemperatures();
#if defined(RTC)
        if (timeReceived)
        {
            sleep(preReadMs);
        }
        else
        {
            wait(preReadMs);
        }
#else
        wait(preReadMs);
#endif
    }

    // Force reading sensor, so it works also after sleep()
    bool readDhtOk = dht.read() == dht::OK;

    if (traitement)
    {
        // Get temperature
        float temperature = dsTemp.getTempC(deviceTemperature);
        if (!isnan(temperature) && (temperature != -127))
        {
            ligne1 = String(temperature, 1) + "'C";//"\260C";
//            if (!metric)
//            {
//                temperature = dsTemp.toFahrenheit(temperature);
//            }
            if (startup)
            {
                send(temperatureMsg.set(temperature, 1));
            }
            temperatureAverage.addSample(temperature);

#ifdef MY_DEBUG
            Serial.print("T: ");
            Serial.println(temperature);
#endif
        }

        if (readDhtOk)
        {
            // Get humidity from DHT library
            float humidity = dht.getHumidity() / 10.0;
            ligne2 = String(humidity, 0) + "%";
            if (startup)
            {
                send(humidityMsg.set(humidity, 1));
                //            send(temperatureDhtMsg.set(dht.getTemperature() / 10.0, 1));
            }
            humidityAverage.addSample(humidity);

#ifdef MY_DEBUG
            Serial.print("H: ");
            Serial.println(humidity);
#endif
        }


        linkOk = isTransportReady();
        cycleCount++;
        if (cycleCount == cycleCountSize)
        {
            send(temperatureMsg.set(temperatureAverage.average(), 1));
            send(humidityMsg.set(humidityAverage.average(), 0));
            cycleCount = 0;
        }
    }

#if defined(RTC)
    static bool affichageTemp = true;
    if (((rtc.now().second() / 5) % 2) == 0)
    {
        if (!affichageTemp)
        {
            affichageTemp = true;
            afficher = true;
        }
    }
    else
    {
        if (affichageTemp)
        {
            affichageTemp = false;
            afficher = true;
        }
    }
#endif
    
    if (afficher)
    {
        String* pLigne1 = &ligne1;
        String* pLigne2 = &ligne2;
#if defined(RTC)
        if (timeReceived)
        {
            pLigne2 = &ligne3;
            if (!affichageTemp)
            {
                pLigne1 = &ligne2;
            }
            //ligne1 = String(rtc.now().second());
        }
#endif
        printText(*pLigne1, *pLigne2);
    }
    
#if defined(RTC)
    if (timeReceived)
    {
        sleep(pollingCycle);
        if (!sync)
        {
            if ((rtc.now().minute() % 6) == 0)
            {
                sync = true;
                cycleCount = cycleCountSize - 1;
            }
        }
    }
    else
    {
        wait(pollingCycle);//cycleMs - preReadMs);
        compteurcycleMs += pollingCycle;
    }
#else
    {
        sleep(pollingCycle);//cycleMs - preReadMs);
        compteurcycleMs += pollingCycle;
    }
#endif
    // on regarde s'il faut allumer
    if ((digitalRead(ttp223Pin) == HIGH) || startup)
    {
#if defined(RTC)
        if (timeReceived)
        {
            compteurDisplayOn = dureeDisplayOn / pollingCycle + 1;
        }
        else
#endif
        {
            compteurDisplayOn = dureeDisplayOn / cycleMs + 1;
        }
        display.setPowerSave(0);
    }
    else if (compteurDisplayOn > 0)
    {
        compteurDisplayOn--;
        if (compteurDisplayOn == 0)
        {
            display.setPowerSave(1);
        }
    }

    if (startup)
    {
        startup = false;
    }
}

void printText(String ligne1, String ligne2)
{
    display.firstPage();
    do {
        display.setCursor(20, 30);
        display.print(ligne1);
        if (ligne1.endsWith("%"))
        {
            display.drawBitmap(0, 12, 2, 16, iconHumidity);
        }
        else
        {
            display.drawBitmap(0, 12, 2, 16, iconTemperature);
        }
        display.setCursor(20, 60);
        display.print(ligne2);
        if (ligne2.endsWith("%"))
        {
            display.drawBitmap(0, 42, 2, 16, iconHumidity);
        }
        if (linkOk)
        {
#if defined(RTC)
            if (!timeReceived)
            {
                display.drawBitmap(112, 42, 2, 8, iconLink);
            }
            else
#endif
            {
                display.drawBitmap(112, 42, 2, 16, iconLink);
            }
        }
    }
    while (display.nextPage());
}

#if defined(RTC)
// This is called when a new time value was received
void receiveTime(unsigned long controllerTime)
{
    // Ok, set incoming time
    rtc.setEpoch(controllerTime);
    //Serial.print("receiveTime");
    timeReceived = true;
}
#endif


