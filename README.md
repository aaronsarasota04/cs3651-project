# AI Environment Sensor

**Aaron Rahim**  
**CS 3651 – Final Project Documentation**  
**December 16, 2026**

## Hardware Components

- **BME280** – Measures temperature, humidity, and air pressure.
- **LTR-390** – Measures light intensity and UV index.
- **16x2 LCD** – Displays sensor readings and the prediction from the machine learning model running on the ESP32.
- **DC-DC Battery Voltage Converter** – The LCD requires a 5V input, while the sensors require 3.3V. A voltage converter is needed to generate 5V from a 3.7V battery.
- **Soldered Protoboard** – Used to route wires to the correct pins on the ESP32.

**Figure 1: Pinout Diagram**

## Libraries Used

### Python (Web Server)

The following libraries are used to create a web server that collects data from the ESP32 in JSON format:

- Flask
- request
- jsonify

### Python (Machine Learning Model)

The following libraries are used to train the machine learning model:

- NumPy
- Pandas
- Scikit-Learn
- os

### ESP32 (Arduino)

The following libraries are used by the code running on the ESP32:

- `Adafruit_BME280.h`
- `Adafruit_LTR390.h`
- `LiquidCrystal_I2C.h`
- `Wire.h`
- `WiFi.h`
- `HTTPClient.h`

## Parts I Designed Myself

- **Enclosure:** Designed an enclosure for the microcontroller and sensors. It consists of two parts: the bottom lid and the main enclosure. The main enclosure has a slanted section with a hole to mount the LTR-390. The BME280 is mounted on the bottom of the back side of the enclosure.

## Skills Learned Beyond Skill Demos

- **Connecting Wi-Fi to the ESP32** – Most of the Wi-Fi code is from Arduino, but I had to learn how to connect the ESP32 to Georgia Tech's networks through `portal.lawn.gatech`.
- **Building a Simple Flask Web Server** – Created a Flask endpoint to receive sensor data transmitted by the ESP32.
- **Soldering to a Protoboard** – Most of the skill demos involved using a solderless breadboard.
- **Battery-Powering an ESP32** – Learned how to power an ESP32 and multiple components that require different voltage inputs.

## Iterative Development Process

### Step 1: Order Components

Ordered the BME280 and LTR-390 sensors. The LCD was already included in the class kit.

### Step 2: Initial Breadboard Setup

Connected all three I2C components to the ESP32 using a solderless breadboard. Wrote code to ensure the sensors were reading data and producing output through the LCD.

### Step 3: Battery Power Setup

On the back of the battery converter module, removed the appropriate connection so the input is 3.3V and the output is 5V.

A JST connector was soldered to the protoboard and connected to the input terminals so that a battery could be connected.

### Step 4: Wi-Fi and Web Server Integration

Added code to connect the ESP32 to Wi-Fi. I also created a Flask endpoint to receive data sent from the ESP32.

**Note:** Both the Arduino Wi-Fi module and AI assistance were used to write the code for connecting to Wi-Fi.

**Notes on Code:**

The sampling rate can be changed by modifying `MODEL_INTERVAL` to the desired time interval in milliseconds and training the appropriate dataset (Step 5).

The model uses the three past readings, including the current reading, at the specified sampling interval to predict the temperature at the next time interval.

### Step 5: Machine Learning Model Development

Gathered weather data from the following source:

[Iowa Environmental Mesonet – ASOS 1-Minute Data Request](https://mesonet.agron.iastate.edu/request/asos/1min.phtml)

Saved the temperature, dew point, and pressure data as `.txt` files.

Wrote Python code to:

1. Preprocess the collected weather data.
2. Train a neural network with two hidden layers containing 16 and 8 neurons, respectively.
3. Predict the temperature 10 minutes into the future.
4. Convert the trained model into a `.h` file that can be imported by the ESP32.

I then verified that the model was producing sensible predictions and displaying the output on the LCD.

### Step 6: Transfer Components to Protoboard

Carefully transferred all components from the solderless breadboard and soldered them onto the protoboard.

The completed product can be powered through the ESP32's UART port or by using a battery.

### Step 7: Design and 3D Print the Enclosure

I planned the enclosure to cover the protoboard while leaving enough room to mount the sensors correctly.

The biggest challenge was ensuring that the BME280 was not exposed to sunlight while allowing the LTR-390 to remain exposed.

The initial design, shown in Figure 2, included the following openings:

- **Hole 1:** LCD mounting opening.
- **Hole 2:** LTR-390 mounting opening.
- **Hole 3:** Opening for the JST battery connector.

The BME280 was initially intended to be mounted inside the enclosure.

The dimensions of the rectangular space at the bottom were initially designed to be 2 mm larger than the dimensions of the protoboard in each direction.

However, there were several issues with the first 3D print. Despite being 2 mm larger in all directions, the enclosure was too small for all the components to fit.

Hole 1 fit the LCD perfectly, but there was insufficient space for the wire connectors behind it. As a result, the LCD bulged inward instead of sitting comfortably in place.

**Figure 2: Enclosure Design**

I enlarged the lengths of edges **a** and **b**, doubling the length of edge **a**, and increased edge **c** by a few millimeters before printing the enclosure again.

The final dimensions were:

| Edge | Dimensions |
|---|---|
| a and b | 150 × 80 mm |
| c and d | 75 × 25 mm |

### Step 8: Mount Components Inside the Enclosure

At this stage, my goal was to mount the components inside the enclosure as effectively as possible.

I inserted the LTR-390 and LCD and used tape to hold them against their respective openings.

Screws were initially considered, but due to time constraints and the lack of compatible screws, I decided to use tape for the prototype.

### Step 9: Testing – Part 1

The product was now ready to be tested outdoors.

An issue was discovered during testing: the temperature readings were approximately 10–15 degrees higher than the actual air temperature.

This was caused by heat generated by the electrical components and the black casing of the BME280, which absorbs heat.

**Figure 3: Components Placed Inside the Enclosure**

### Step 10: Relocate the BME280

The BME280 was hot-glued to the exterior back wall of the enclosure to improve the accuracy of its readings, as shown in Figure 3.

However, the sensor still reads approximately 10 degrees higher than the actual temperature when exposed to direct sunlight.

Additionally, when the device is moved outdoors from room temperature, it takes approximately 10 minutes for the sensor to correctly read the surrounding air temperature.

### Step 11: 3D Print the Bottom Lid

The bottom lid was designed using the same dimensions as edges **a** and **b** in Figure 2.

A 2 mm extrusion was added on all sides so that the lid could hook onto the enclosure.

## Lessons Learned

- **A functional project also needs good aesthetics.** Correct code and electrical connections alone do not make a great project. An aesthetically pleasing enclosure can make the product more appealing to potential customers.
- **Keep electrical connections organized.** Electrical connections should be made neatly using appropriate materials. For example, if an entire breadboard is not needed, consider switching to a smaller breadboard or a soldered protoboard if no further hardware changes are anticipated.
- **Use headers for wire connections.** Use male and female headers to connect wires to a soldered protoboard instead of soldering each wire directly to the board. This helps avoid short circuits and keeps the wiring neater.
- **Test code periodically.** Test the code whenever making hardware changes to ensure that everything continues to function correctly.
- **Debug before soldering.** If a project involves soldering wires onto a protoboard, first establish and test the electrical connections on a solderless breadboard. Once everything works, carefully transfer the setup to the soldered protoboard, documenting the connections beforehand.
- **Account for wiring space when designing enclosures.** When 3D printing an enclosure that contains a protoboard with wires extending from it, ensure that the enclosure is at least 1.5 times the dimensions of the protoboard to allow the components to fit comfortably. If a smaller enclosure is desired, find ways to reduce the length of the wires.

## Final Product
