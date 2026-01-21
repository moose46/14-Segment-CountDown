#include <Wire.h>
#include <Adafruit_GFX.h>
#include "Adafruit_LEDBackpack.h"
#include <Wire.h> // must be included here so that Arduino library object file references work
#include <RtcDS3231.h>
RtcDS3231<TwoWire> Rtc(Wire);

#define DISPLAY_ADDRESS 0x70
#define DISPLAY_ADDRESS2 0x71

Adafruit_AlphaNum4 disp = Adafruit_AlphaNum4();

String text_to_display = "  Hello CAROL 9-1-2026  ";
int string_pointer = 0;
char display_buffer[4];
long last_display_refresh = 0L;

uint8_t position;

void printDateTime(const RtcDateTime &dt)
{
  char datestring[26];

  snprintf_P(datestring,
             countof(datestring),
             PSTR("%02u/%02u/%04u %02u:%02u:%02u"),
             dt.Month(),
             dt.Day(),
             dt.Year(),
             dt.Hour(),
             dt.Minute(),
             dt.Second());
  Serial.print(datestring);
}

// handy routine to return true if there was an error
// but it will also print out an error message with the given topic
bool wasError(const char *errorTopic = "")
{
  uint8_t error = Rtc.LastError();
  if (error != 0)
  {
    // we have a communications error
    // see https://www.arduino.cc/reference/en/language/functions/communication/wire/endtransmission/
    // for what the number means
    Serial.print("[");
    Serial.print(errorTopic);
    Serial.print("] WIRE communications error (");
    Serial.print(error);
    Serial.print(") : ");

    switch (error)
    {
    case Rtc_Wire_Error_None:
      Serial.println("(none?!)");
      break;
    case Rtc_Wire_Error_TxBufferOverflow:
      Serial.println("transmit buffer overflow");
      break;
    case Rtc_Wire_Error_NoAddressableDevice:
      Serial.println("no device responded");
      break;
    case Rtc_Wire_Error_UnsupportedRequest:
      Serial.println("device doesn't support request");
      break;
    case Rtc_Wire_Error_Unspecific:
      Serial.println("unspecified error");
      break;
    case Rtc_Wire_Error_CommunicationTimeout:
      Serial.println("communications timed out");
      break;
    }
    return true;
  }
  return false;
}

void setup()
{

  delay(5000);
  Serial.begin(9600);
  Serial.println("Serial OK");
  Serial.print("compiled: ");
  Serial.print(__DATE__);
  Serial.println(__TIME__);
  //  Max position: 32767
  Rtc.Begin();
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(3000 /* us */, true /* reset_on_timeout */);
#endif

  RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
  printDateTime(compiled);
  Serial.println();
  if (!Rtc.IsDateTimeValid())
  {
    if (!wasError("setup IsDateTimeValid"))
    {
      // Common Causes:
      //    1) first time you ran and the device wasn't running yet
      //    2) the battery on the device is low or even missing

      Serial.println("RTC lost confidence in the DateTime!");

      // following line sets the RTC to the date & time this sketch was compiled
      // it will also reset the valid flag internally unless the Rtc device is
      // having an issue

      // Rtc.SetDateTime(compiled);
    }
  }

  if (!Rtc.GetIsRunning())
  {
    if (!wasError("setup GetIsRunning"))
    {
      Serial.println("RTC was not actively running, starting now");
      Rtc.SetIsRunning(true);
    }
  }

  RtcDateTime now = Rtc.GetDateTime();
  if (!wasError("setup GetDateTime"))
  {
    if (now < compiled)
    {
      Serial.println("RTC is older than compile time, updating DateTime");
      Rtc.SetDateTime(compiled);
    }
    else if (now > compiled)
    {
      Serial.println("RTC is newer than compile time, this is expected");
    }
    else if (now == compiled)
    {
      Serial.println("RTC is the same as compile time, while not expected all is still fine");
    }
  }

  // never assume the Rtc was last configured by you, so
  // just clear them to your needed state
  Rtc.Enable32kHzPin(false);
  wasError("setup Enable32kHzPin");
  Rtc.SetSquareWavePin(DS3231SquareWavePin_ModeNone);
  wasError("setup SetSquareWavePin");

  position = 0;
  disp.begin(DISPLAY_ADDRESS2);
  disp.writeDigitAscii(0, '0');
  disp.writeDigitAscii(1, '9');
  disp.writeDigitAscii(2, '0');
  disp.writeDigitAscii(3, '1');
  disp.setBrightness(4);
  disp.writeDisplay();
  disp.begin(DISPLAY_ADDRESS);
  disp.writeDigitAscii(0, '2');
  disp.writeDigitAscii(1, '0');
  disp.writeDigitAscii(2, '2');
  disp.writeDigitAscii(3, '6');
  disp.setBrightness(4);
  disp.writeDisplay();
  // disp.clear();
}

void loop()
{
  if (!Rtc.IsDateTimeValid())
  {
    if (!wasError("loop IsDateTimeValid"))
    {
      // Common Causes:
      //    1) the battery on the device is low or even missing and the power line was disconnected
      Serial.println("RTC lost confidence in the DateTime!");
    }
  }

  RtcDateTime now = Rtc.GetDateTime();
  if (!wasError("loop GetDateTime"))
  {
    // printDateTime(now);
    // Serial.println();
    disp.begin(DISPLAY_ADDRESS);

    disp.writeDigitAscii(0, now.Hour() / 10 + '0');
    disp.writeDigitAscii(1, now.Hour() % 10 + '0');
    disp.writeDigitAscii(2, now.Minute() / 10 + '0');
    disp.writeDigitAscii(3, now.Minute() % 10 + '0');
    disp.setBrightness(4);
    disp.writeDisplay();
    disp.begin(DISPLAY_ADDRESS2);
    disp.writeDigitAscii(0, now.Month() / 10 + '0');
    disp.writeDigitAscii(1, now.Month() % 10 + '0');
    disp.writeDigitAscii(2, now.Day() / 10 + '0');
    disp.writeDigitAscii(3, now.Day() % 10 + '0');
    disp.setBrightness(4);
    disp.writeDisplay();
  }

  // RtcTemperature temp = Rtc.GetTemperature();
  // if (!wasError("loop GetTemperature"))
  // {
  //   temp.Print(Serial);
  //   // you may also get the temperature as a float and print it
  //   // Serial.print(temp.AsFloatDegC());
  //   Serial.println("C");
  // }

  delay(1000 * 60); // one second
}
