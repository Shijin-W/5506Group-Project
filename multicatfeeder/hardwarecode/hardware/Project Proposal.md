# Project Proposal CITS5506: Internet of Things

## 1. Name of Project:

```
Smart Multi-Cat Feeder
```

## 3. Why do you want to do this project; What is the problem? What is the benefit of

## its solution? What is the impact of the solution?

**(1) Why this project**

```
● Multi-cat households need a better way to feed each cat correctly and fairly.
● Different cats may require different portion sizes, feeding times, or special diets.
● A smart feeder can reduce manual effort and provide more reliable daily feeding management for
owners.
```

**(2) Problems to solve:**

```
● Existing feeders often cannot control which cat is eating, so one cat may steal another cat’s food.
● Cats with special dietary needs may eat the wrong food, while others may overeat.
● Many conventional feeders also provide limited monitoring, so owners cannot easily track whether each
cat is eating normally.
```

**(3) Benefits and Impacts:**

```
● This helps reduce food stealing, overeating, and food waste, while improving feeding accuracy.
● Feeding records can also help owners detect unusual eating behavior earlier, which may support better
pet health and easier long-term care.
```

## 4. Existing solutions

The market for smart pet feeders has grown rapidly with the increasing demand for automated feeding,
portion control, and remote monitoring. Existing solutions fall into three main categories: timed
automatic feeders, RFID- or microchip-based feeders, and app-connected smart feeders. Recent IoT
research also indicates that pet feeding can be combined with remote control and monitoring
capabilities [1], [2].

Existing products have addressed some practical issues. RFID- or microchip-based feeders can restrict
feeding privileges for specific pets, which is very useful in multi-pet households. App-connected feeders

support timed feeding, motion control, and feeding logs [1], [2]. Recent research on IoT-based feeder
systems also demonstrates that remote monitoring and automated feeding are technically feasible [1],
[2].

```
Diagram 1. Products comparison
```

However, current solutions still have significant limitations. RFID feeders typically only control feeding
privileges and cannot measure actual food intake. Feeders connected to apps can record feeding times
or events, but may not be able to measure a specific cat's intake (in grams) [1], [2]. This is a critical
issue for multi-cat households, as it requires tracking both the pet's identity and actual intake.
Furthermore, decreased appetite is an important early clinical symptom in cats, so continuous
monitoring of intake has significant health value [4], [5].

Given these limitations, our proposed system employs RFID-based identification, weighing sensor-
based intake measurement, and cloud-based analytics [1], [2], [4], [5].

## 5. Methodology, System Design, Functionalities and Subsystem Interdependence

### 5.1 Project Scope and Conceptual Design

The main functions include:

```
● Cat identification (based on RFID)
● Controlled feeding (each cat can only access its own assigned feeding bowl)
● Food intake recording
● Food intake data analysis and visualization
● Health alerts based on feeding behavior
```

The system follows a typical IoT layered architecture:

```
● Sensing Layer : RFID reader and load cell sensor for collecting cat identity and feeding data
● Edge Layer : ESP32 microcontroller for local data processing and device control
● Communication Layer : Wi-Fi for data transmission between device and server
● Platform Layer : Server system (Node.js) and SQLite database for data storage and processing
● Analytics Layer : Web application for data visualization and user interaction
```

For future work, the system can be extended with additional health management and automated food
refill features. We can add a weight measurement module for monitoring cats’ weight. By combining
weight data with food intake records, the system can evaluate obesity risks. Furthermore, we can add
an automated food refill module to reduce human effort and achieve scheduled, precise portions
feeding management.

```
Diagram 2. Mind map for product features
```

### 5.2 Hardware Selection

**Microcontroller** :

```
● ESP32 is selected as the core controller in our project. Compared with Raspberry Pi, ESP32 has
lower power consumption, lower cost, and it has sufficient processing capability and built-in Wifi
module which is suitable for this project.
```

**RFID Tag & Reader** :

```
● Passive RFID technology is used for cat identification. Passive tags do not require a power
source and are suitable for long-term use. The RFID reader can quickly detect and read tag
information within a short range. Compared with vision-based methods, RFID is more stable and
easier to implement.
```

**Weight Sensor** :

```
● A load cell with an analog-to-digital converter (e.g., HX711) is used to measure food weight. This
setup provides high accuracy of measuring food intake.
```

**Actuator** :

```
● A stepper motor is used to control the feeding mechanism. It provides precise and stable
movement, allowing accurate control of the feeding structure.
```

### 5.3 Software Development

The system uses a hybrid architecture which combines local processing and cloud synchronization to
ensure reliability and scalability.

On the device, ESP32 is programmed using C/C++ to handle RFID reading, weight data collection, and
motor control. The device also sends data to the server via Wi-Fi. RFID verification is performed locally
on the ESP32 to ensure the system can still work when the network is unavailable, while data is
synchronized with the server when the connection is available.

On the server, we will use Node.js as our backend framework, and SQLite as the database. The server
handles data storage, processing, and health analysis.

On the frontend, a web application is developed to display feeding data, health alerts and a user
interface for cat ID management.

### 5.4 Testing and Improvement

Testing is conducted in three stages:

**(1) Unit Testing**

```
● RFID recognition accuracy
● Load cell calibration and measurement accuracy
● Stepper motor control precision
● Local ID verification logic testing
● Motor control timing and rotation accuracy
● Data transmission function testing
```

**(2) Integration Testing**

```
● Communication between ESP32 and server
● Complete feeding process testing
● Synchronization between local device and server
```

**(3) Stress Testing**

```
● Cats repeatedly entering and leaving the feeder
● One cat leaves and another cat immediately enters the feeder
● Long-term continuous system operation
```

### 5.5 Functionality of Our Solution

**a. Cat Identification**

To solve the problem of cat identification, RFID technology is used to determine which cat is attempting
to access the feeder. Each cat wears a collar with a unique RFID tag.

The RFID reader is designed to be positioned close to the collar RFID tag while the cat is in a feeding
posture, ensuring stable detection during feeding and preventing accidental bowl movement. When the
cat enters the feeder and reaches the feeding position, the reader detects the tag and sends the ID to
ESP32.

To ensure system reliability, ID verification is run locally on ESP32. This allows the system to identify
the specific cat and select the corresponding feeding bowl even when the network is unavailable.

**b. Controlled Feeding**

A circular cover with a notch is used to cover all feeding bowls. Under normal conditions, all bowls are
hidden under the cover.

After successful identification, the system sends a control signal to the stepper motor to rotate the
feeding bowl to the opening of the cover, allowing the cat to access the food.

When the RFID signal is no longer detected for a short period (e.g., 3 seconds) or when the feeding
time ends, the system rotates the bowl back to the covered area. This design prevents other cats from
accessing the food.

**c. Food Intake Monitoring**

A load cell is used to track food intake. Each feeding bowl is equipped with a load cell.

The system records the initial weight at the start of feeding and the final weight at the end. The
difference is calculated as the food intake. Then upload the food intake data to the server for storage
and further analysis.

**d. Feeding Data Visualization**

All feeding data (time, cat ID, and intake) are uploaded and stored in the database. The web application
will fetch the feeding data from the server and present it to users, helping users understand the cats’
feeding patterns and history records.

**e. Health Alert**

The system analyzes feeding behavior based on historical data. If there is a significant change, such as
a rapid reduction in food intake or abnormal feeding frequency, a health alert will be displayed on the
web interface.

**f. Cat ID Management**

To handle cases where RFID tags are lost or damaged, the system supports RFID tag management.
Users can bind, remove or rename RFID tags through the web interface. The new data is stored on the
server and synchronized to ESP32 for local verification.

```
Diagram 3. Framework of product solution
```

### 5.6 Subsystems Process

**5.6.1 Cat Identification and Feeding Control**

```
● The cat enters the detection range of the RFID reader
● The RFID tag is activated by the reader’s signal
● The tag sends its unique ID to the reader
● The reader converts the signal into digital data and sends it to ESP
● ESP32 verifies the ID using the local authorized list
● If authorized, a control signal is sent to the stepper motor to rotate the bowl to the open position
● The system records the feeding start time
● When the tag is no longer detected or the maximum feeding time is reached, the system rotates
the bowl back to the closed position
● The feeding end time is recorded and data is sent to the server
Diagram 4. Cat Identification and Feeding Control
```

**5.6.2 Food Intake Monitoring**

```
● The load cell continuously measures food weight
● The initial weight is recorded at the start of feeding
● The final weight is recorded at the end
● Food intake is calculated
● Data is transmitted to the server via Wi-Fi
● The server processes and stores the data
Diagram 5. Food Intake Monitoring
```

**5.6.3 Cat ID Management**

```
● The user initiates tag binding from the web interface
● The RFID reader enters reading mode
● The user places the RFID tag near the reader
● The reader reads the tag ID and sends it to ESP
● ESP32 synchronizes the authorized ID list and sends data to the server
● The server stores the ID along with cat-related information (e.g., name)
Diagram 6. Cat ID Management
```

**5.6.4 Cat Health Analysis**

```
● Food Intake Report : All feeding data, including cat name, start time, end time, and food intake,
are stored on the server. The system generates tables or charts for users to view on the web
interface.
● Health Alert : The system compares current data with historical data and generates alerts when
abnormal patterns are detected
```

### 5.7 Interdependence of Subsystems

```
● The food intake monitoring subsystem relies on the cat identification subsystem to determine
which feeding bowl is being used, so that the correct weight data can be recorded for each cat.
● The health analysis subsystem depends on long-term feeding data collected by the food intake
monitoring subsystem.
● The cat identification subsystem depends on the cat ID data managed by the ID management
subsystem, as the authorized ID list can be updated or modified through the system.
```

## 6. Work Distribution and Project Timeline.

```
Name of Student Student Work Assigned Reason for the Assignment
Junlong Huang Setting up the RFID
reader ,programming the
ESP32 and stepper motor
control for the feeding access.
Experienced in embedded
programming and hardware
control tasks which involves
device logic and device
operation.
Robin Varughese Mathew Load the cell and setup HX711 ,
work on food intake
monitoring logic, and help with
hardware testing and
calibration.
Due to the knowledge in sensor
integration, measurement
accuracy testing, and subsystem
calibration.
Shijin Wang Developing the backend
node.js. Setup the SQLite
database , Wi-Fi data
transmission, also work on
server-side data handling.
Good knowledge in backend
programming, database
management, and
communication between device
and server.
Lizhou Xiong Develop the web application,
assemble data needed for
visualization, RFID tag
management interface, and
health alert display.
Good Knowledge in frontend
implementation, user interface
design, and aware of feeding
records and alerts.
```

### Project Tasks (in Weeks)

#### Tasks Apr 5 -

```
12
Apr 12-
19
Apr 20 -
26
Apr 26-
May 3
May 3-
10
May 10 -
17
Hardware preparation and
component testing
RFID identification subsystem
development
Feeding control subsystem
development
Food intake monitoring subsystem^
Backend server, database, and Wi-
Fi communication
Web application and data
visualization
Health alert and RFID tag
management
System integration
Testing, debugging, and
improvement
Final report writing and
presentation preparation
```

**Detailed Phases**

```
a. Hardware preparation and component testing
Collect the main hardware components and test each of them separately to identify any wiring or
calibration problems. This includes the ESP32, RFID reader, RFID tags, load cell, HX711, and
stepper motor.
Assigned to: Junlong Huang, Robin Varughese Mathew.
b. RFID identification subsystem development
```

Develop the RFID system to identify which cat is trying to access the feeder. RFID reader will detect
the tag attached to the cat, at that time ESP32 will verify the tag using the local authorized list.
**Assigned to:** Junlong Huang, Robin Varughese Mathew.

**c. Feeding control subsystem development**

Implement the feeder control logic. After RFID identification, the ESP32 will send a control signal to
the stepper motor so that the correct feeding bowl rotates into position. Also implement logic for
closing the bowl after the cat leaves or when feeding time ends.
**Assigned to:** Junlong Huang, Robin Varughese Mathew.

**d. Food intake monitoring subsystem**

Develop the food intake monitoring function. Calculate the intake amount by taking the difference in
the food weight at the start and end of the feeding section. Repeated measurement testing and
calibration will be carried out.
**Assigned to:** Robin Varughese Mathew, Shijin Wang.

**e. Backend server, database, and Wi-Fi communication**

Develop the backend system using Node.js and SQLite with mock data. Also implement Wi-Fi
communication for the data collected by the ESP32 to be transmitted to the server. Also to collect the
data such as cat ID, feeding times, and intake values into the database.
**Assigned to:** Shijin Wang.

**f. Web application and data visualization**

Develop the frontend system, that is the web application to display feeding records, food intake
history, and cat-related details. Add simple tables or charts to make it user friendly.
**Assigned to:** Lizhou Xiong.

**g. Health alert and RFID tag management**

Develop the health alert and tag management functions to compare current feeding data with the
previous records to show any alerts if any unusual patterns found. Also allow user to edit RFID tags
in the web interface.
**Assigned to:** Junlong Huang, Shijin Wang, Lizhou Xiong.

**h. System integration**

To integrate all the functions into one system by combining RFID identification, feeding control, food
intake monitoring, backend storage, and frontend display to make sure the full process works fine.
Also, in backend need to use the real time data instead of the mock data used earlier while defining
the database.
**Assigned to:** All students.

**i. Testing, debugging, and improvement**

Perform the testing of the whole system which includes checking accuracy of RFID recognition,
motor control timing, load cell calibration, server communication, and long-term reliability. After
testing, fix the issues occurred to improve the system performance.
**Assigned to:** All students.

```
j. Final report writing and presentation preparation
Prepare the written report and finalize on the demonstration to be shown.
Assigned to: All students.
```

## 7. Hardware required

```
S.Nr Items Description Available at
UWA (Yes/No)
Cost Web address Delivery
Time
1 ESP32 Development Board Yes 18.8 https://core-
electronics.com.au/fireb
eetle-board-esp32-e-
arduino-compatible.html
```

##### 3

```
2 RFID Reader Module Yes 15.95 https://www.altronics.co
m.au/p/z6356-mfrc522-
contactless-rfid-
breakout-module/
```

##### 5

```
3 RFID/NFC Tag *2 No 2.8 https://core-
electronics.com.au/wirel
ess/nfc-rfid/tags.html
```

##### 3

```
4 Makerverse Load Cell Kit *2 Yes 26.65 https://core-
electronics.com.au/make
rverse-load-cell-kit.html
```

##### 4

```
5 Stepper Motor + Driver Yes 9.95 https://www.altronics.co
m.au/p/z6330-funduino-
5v-stepper-motor-
deceleration-with-
control-board/
```

##### 5

```
6 5V DC 2A Power Supply
Adapter
Yes 21.95 https://www.altronics.co
m.au/p/m8904a-
powertran-5v-dc-2a-
fixed-2.1mm-tip-
appliance-plugpack/
```

##### 5

```
7 Solderless Breadboard Yes 3.95 https://core-
electronics.com.au/solde
rless-breadboard- 830 - tie-
point-zy-102.html
```

##### 4

```
8 Jumper Wire 10cm Yes 3.20 https://core-
electronics.com.au/male-
to-female-dupont-line-
40 - pin-10cm-24awg.html
```

##### 4

```
9 USB 2.0 Cable Yes 1.50 https://core-
electronics.com.au/usb-
cable-type-a-to-micro-b-
1m.html
```

