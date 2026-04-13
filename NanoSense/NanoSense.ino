/*
Arduino Nano 33 Sense rev2 BLE with headers
*/

//..... Libraries
#include <Arduino_HS300x.h>    // Temperature & Humidity Sensor
#include <Arduino_LPS22HB.h>   // Pressure Sensor
#include <Arduino_APDS9960.h>  // Radiation Sensor
#include <phyphoxBle.h>        // Bluetooth to phyphox

//..... Fixed Interval
unsigned long count_1hz = 0;
const unsigned long interval_1hz = 1000;
unsigned long led_interval_1hz = 0;

//..... altitude
float Pres0_hPa = 1013.25;  // 950 - 1013.25 - 1050
float barometric_altitude = 0;
float hypsometric_altitude = 0;

// APDS
float integration_val = 219.0;   // 0 = 712ms (min); 219 = 103ms (default); 255 = 2.78 ms (max)
float gain_multiplier = 4.0;     // _1x (direct sun); _4x (default indoor); _64x (dark)
float irradiance = 0;            // W/m2

//..... void setup
void setup() {
  Serial.begin(9600);
  while (!Serial)
    ;

  //..... init sensors
  Serial.println("Initiate Sensors");
  f_init_sensor(HS300x.begin(), "HS300x");
  f_init_sensor(BARO.begin(), "BARO");
  f_init_sensor(APDS.begin(), "APDS");

  //..... APDS
  // APDS.setATIME(integration_val);
  // APDS.setADCGain(gain_multiplier);
  
  //..... Phyphox Setup
  PhyphoxBLE::start("NanoSense");
  PhyphoxBleExperiment myExp;
  myExp.setTitle("NanoSense");
  myExp.setDescription("Exploring NanoSense");

  //..... Phyphox Graphs
  PhyphoxBleExperiment::View mainView;
  f_phyphox_graph(mainView, 1, "Temperature", "T", "°C");
  f_phyphox_graph(mainView, 2, "Relative Humidity", "RH", "%");
  f_phyphox_graph(mainView, 3, "Pressure", "P", "hPa");
  //f_phyphox_value(mainView, 4, "Pressure_0", "hPa");
  //f_phyphox_graph(mainView, 5, "Altitude", "H", "m");
  f_phyphox_graph(mainView, 4, "Irradiance", "I", "W/m2");

  myExp.addView(mainView);
  PhyphoxBLE::addExperiment(myExp);

  //..... init count
  count_1hz = millis();

}  // void setup

//..... void loop
void loop() {

  //..... poll to keep BLE connection alive
  PhyphoxBLE::poll();

  //..... 1Hz
  if (millis() - count_1hz >= interval_1hz) {

    //..... increment count by interval
    count_1hz += interval_1hz;

    //..... Radiation
    float r = NAN, g = NAN, b = NAN, c = NAN;
    // Read color.
    if (APDS.colorAvailable()) {
      int r_raw, g_raw, b_raw, c_raw; 
      APDS.readColor(r_raw, g_raw, b_raw, c_raw);
      r = (float)r_raw;
      g = (float)g_raw;
      b = (float)b_raw;
      c = (float)c_raw;
    }
    
    irradiance = f_irradiance(c, gain_multiplier, integration_val);

    //..... serial print Radiation
    f_serial_print(" b:", b);
    f_serial_print(" r:", r);
    f_serial_print(" g:", g);
    f_serial_print(" c:", c);
    f_serial_print(" Irradiance(W/m2):", irradiance);

    //..... read sensor HS300x
    float temperature_nano_HS300x = HS300x.readTemperature();
    float RH_nano_HS300x = HS300x.readHumidity();
    //..... serial print HS300x
    f_serial_print(" Temp(°C):", temperature_nano_HS300x);
    f_serial_print(" RH(%):", RH_nano_HS300x);            

    //..... read sensor LPS22HB
    float pressure_nano_LPS22HB = BARO.readPressure() * 10;  
    float temperature_nano_LPS22HB = BARO.readTemperature(); 
    //..... serial print LPS22HB
    f_serial_print(" Pres(hPa):", pressure_nano_LPS22HB);
    // f_serial_print(" Temp2(°C):", temperature_nano_LPS22HB);

    //..... altitude Barometric & Hypsometric (m)
    barometric_altitude = f_barometric_altitude(pressure_nano_LPS22HB, Pres0_hPa);
    hypsometric_altitude = f_hypsometric_altitude(pressure_nano_LPS22HB, Pres0_hPa, temperature_nano_HS300x, RH_nano_HS300x, hypsometric_altitude);
    // //..... serial print altitude
    // f_serial_print(" bar_alt(m):", barometric_altitude);
    // f_serial_print(" hyp_alt(m):", hypsometric_altitude);

    //..... serial print
    Serial.println("\t");

    //..... Phyphox
    PhyphoxBLE::write(temperature_nano_HS300x, RH_nano_HS300x, pressure_nano_LPS22HB, irradiance);
    // PhyphoxBLE::write(pressure_nano_LPS22HB, Pres0_hPa, hypsometric_altitude);
    // PhyphoxBLE::write(irradiance);

    //..... LED
    f_LED_Hex(0x800080);
    led_interval_1hz = millis() + 50;  // Set turn-off deadline

  }  // 1Hz

  //..... LED OFF
  if (millis() >= led_interval_1hz) {
    f_LED_Hex(0x000000);
  }

}  // void loop
