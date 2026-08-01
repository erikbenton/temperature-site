# Temperature Site

This is a "Do It Yourself, On Your Own" project to help cement core IoT techniques, outside course environments.

The fundamentals:
1) Connect to a local wifi Access Point as a Station
2) Use MDNS to give the device an easier address to reach on the network
3) Connect a sensor to the device (I2C LM75A temperature sensor)
4) Initiate a server with REST endpoints to access the sensor (data, control, etc.)
5) Build React site that is hosted on the device that can connect to the sensor endpoints
6) Flash the site onto the flash memory (custom partitions needed)
7) Connect to the site via a browser and view/control/etc. the sensor