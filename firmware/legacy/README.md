# Legacy prototype

`sensor_simulator/sensor_simulator.ino` is the first Wokwi prototype: three potentiometers on GPIO 34, 35
and 32 standing in for temperature (20-50 degC), humidity (20-90 %) and illumination (0-5000).

It is kept for history only. The final circuit uses a DHT22 on GPIO 15 and an LDR module on GPIO 34, and
the trained model's input statistics (for example a mean window temperature of about 12.7 degC, which is
impossible with a 20-50 degC potentiometer range) match that final DHT22 data, not this sketch. Use
`firmware/sensor_data_collection/` to record data.
