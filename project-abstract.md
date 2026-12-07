# Project Abstract

The **IoT-Based Smart Virtual Fencing System for Livestock Monitoring** is designed to provide an efficient and cost-effective solution for managing livestock movement in agricultural fields. Traditional physical fencing methods are often expensive, difficult to maintain, and lack flexibility. This project addresses these challenges by implementing a virtual boundary using geofencing technology.

The system utilizes an ESP32 integrated with a GPS module to track the real-time location of livestock. The collected location data is transmitted to a cloud-based Firebase Realtime Database through WiFi. A web application using Google Maps displays the live position of the animal and provides a virtual boundary for monitoring.

When the livestock approaches the boundary, a buzzer is activated as a warning. If the livestock crosses the defined boundary, a vibration motor is activated. The owner's web dashboard also provides information about the cow's current location and boundary status.

The proposed system combines IoT, GPS, cloud technology, and geofencing to provide a smart livestock monitoring solution. It can reduce manual monitoring effort, improve livestock safety, and help prevent animals from entering restricted areas or agricultural fields.
