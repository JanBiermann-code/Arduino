//..... function LED HEX
void f_LED_Hex(long hexValue) {
  // Extract Red, Green, and Blue components (0-255)
  int r = (hexValue >> 16) & 0xFF;
  int g = (hexValue >> 8) & 0xFF;
  int b = hexValue & 0xFF;

  // Active LOW conversion: (255 - value)
  analogWrite(LEDR, 255 - r);
  analogWrite(LEDG, 255 - g);
  analogWrite(LEDB, 255 - b);
}  // f_LED_Hex

//..... function init sensors
void f_init_sensor(bool success, String sensor_name) {
  if (!success) {
    Serial.print(sensor_name);
    Serial.println(" sensor error!");

    while (1) {
      f_LED_Hex(0xFF0000);  // LED red
      delay(200);
      f_LED_Hex(0x000000);  // LED OFF
      delay(200);
    }
  } else {
    Serial.print(sensor_name);
    Serial.println(" online");

    f_LED_Hex(0x00FF00);  // LED green
    delay(500);
    f_LED_Hex(0x000000);  // LED OFF
    delay(500);
  }
}  // f_init_sensor

//..... function Serial print
void f_serial_print(String name, float value) {
  Serial.print(name);
  Serial.print(value);
}  // f_serial_print

/* 
..... altitude
High Pressure System -> measures lower altitude. 
Low Pressure System -> measures higher altitude.
Rule of Thumb: 1 hPa ~ 8-meter error in altitude.
Pressure at sea level range: severe storm (950) - 990 - average 1013.25 - 1025 - (1050) cold winter day
*/

//..... function Barometric equation
float f_barometric_altitude(float Pres_hPa, float Pres0_hPa) {

  // The Barometric equation
  float barometric_altitude_tmp = 44330.0 * (1.0 - pow(Pres_hPa / Pres0_hPa, 0.1903));

  return barometric_altitude_tmp;
}  // f_barometric_altitude

//..... function Hypsometric equation
float f_hypsometric_altitude(float Pres_hPa, float Pres0_hPa, float Temp_C, float RH, float hypsometric_altitude) {

  // Saturation Vapor Pressure
  // float es = 6.112 * exp((17.67 * Temp_C) / (Temp_C + 243.5));  // Magnus-Tetens Approximation
  float es = 6.1121 * exp((18.678 - Temp_C / 234.5) * (Temp_C / (257.14 + Temp_C)));  // Arden Buck equation

  // Actual Vapor Pressure
  float e = es * (RH / 100.0);

  // Virtual Temperature in Kelvin
  float Temp_v = (Temp_C + 273.15) / (1.0 - 0.378 * (e / Pres_hPa));
  float Temp_v0 = (Temp_C + 273.15) + 0.0065 * hypsometric_altitude;
  float Temp_vavg = (Temp_v0 + Temp_v) / 2;

  // Hypsometric equation (Standard Lapse Rate Model)
  float hypsometric_altitude_tmp = 29.2718 * Temp_vavg * log(Pres0_hPa / Pres_hPa);

  return hypsometric_altitude_tmp;
}  // f_hypsometric_altitude

//..... function Irradiance

float f_irradiance(int clear_counts, int gain_multiplier, float integration_val) {

  // Empirical constant for APDS-9960
  float calibration_factor = 0.045;
  float integration_time = (256-integration_val) * 2.78;

  float irradiance_tmp = (float)clear_counts / (integration_time * gain_multiplier * calibration_factor);

  return irradiance_tmp;
}

//..... function Phyphox Value
void f_phyphox_value(PhyphoxBleExperiment::View& view, int channel, String name, String unit) {

  // Value
  PhyphoxBleExperiment::Value* newValue = new PhyphoxBleExperiment::Value();
  newValue->setLabel(name.c_str());
  newValue->setUnit(unit.c_str());
  newValue->setChannel(channel);
  view.addElement(*newValue);

}  // f_phyphox_graph

//..... function Phyphox Graph
void f_phyphox_graph(PhyphoxBleExperiment::View& view, int channel, String name, String label, String unit) {

  // Value
  f_phyphox_value(view, channel, name, unit);

  // Graph
  PhyphoxBleExperiment::Graph* newGraph = new PhyphoxBleExperiment::Graph();
  newGraph->setLabel("");
  newGraph->setLabelY(label.c_str());
  newGraph->setLabelX("");
  newGraph->setUnitY(unit.c_str());
  newGraph->setStyle("time");
  newGraph->setChannel(0, channel);
  view.addElement(*newGraph);

}  // f_phyphox_graph
