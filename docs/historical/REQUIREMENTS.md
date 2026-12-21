# Requirements Pebble Break Speed

> **Historical.** Superseded by the requirements in [DESIGN.md §2](../design/02_00-requirements.md). Kept for reference only.

This document describes requirements for the Pebble Break Speed watch app. This document shall be used to create DESIGN.md and the resulting DESIGN.md shall supersede this document.

## Purpose
The purpose of this watch app is to provide an estimation of the cue ball speed during a break as a billiards training tool.
This app shall use the watch's built in microphone to  estimate the speed of the cue ball by timing sound impulses between the cue striking the cue ball and the cue ball hitting the object balls assuming a standard table size.
This app is not intended as a professional measurement tool and should be used solely for training and practice purposes.

## Requirements

### Basic
 - This app shall be implemented under an MIT license attributed to "Edward Sandor"
 - All dependencies and references must be given clear attribution in CREDITS.md and in an about section in the apps configuration page (not required on app itself) with appropriate license notices
 - This app shall comply in good faith with all dependency licensing requirements
 - This app shall follow all Pebble ecosystem conventions
 - This app shall use only documented API interfaces

### Supported Hardware
 - Pebble smartwatches running the supported Pebble OS versions
 - Emery and Gabbro must be fully supported, Flint should be fully supported baring technical and display limitations.
   - Older hardware (Aplite, Basalt, Chalk, Diorite) are not supported as they do not support the Pebble SDK microphone APIs
  - Round displays may rearrange UI elements to fit the circular form factor appropriately
  - Smaller screens may abbreviate or truncate certain UI elements to fit the limited display area appropriately
    - Secondary information may be considered for omission on smaller screens

### Dependencies
 - This app should use well maintained industry standard libraries only unless specified
 - Free and Open Source libraries are preferred
 - The [Pebble SDK](https://developer.repebble.com/docs/) shall be used as the core library for interfacing with the watch OS
 - Libraries shall be used for "heavy lifting", however libraries shall only be included if truly necessary
  - Do not add any additional dependencies if needs are met by an already included dependency (or replace existing dependency). i.e., a minimal set of dependencies shall be used
 - Libraries may be included as submodules and use standard procedures for the Pebble ecosystem for the build process

### Core Algorithm
  - The sound of the the cue ball impact will create a broad and sharp spike
    - Standard audio processing techniques should be used to detect the spike in the microphone input corresponding to the cue ball impact
    - Simple filtering techniques such as high-pass filters should be applied to reduce background, wind noise, and other low-frequency disturbances to improve the accuracy of spike detection
  - The target accuracy is ~1 mile per hour for the speed measurement of the cue ball after impact
    - Table condition, ball placement, user's handedness, spin, and other environmental factors are expected to influence the accuracy and should be considered in the measurement algorithm
    - Reasonable corrections should be applied to account for these factors in order to maintain the target accuracy
    - Fine corrections below the intended accuracy should be omitted to avoid overcomplicating the measurement algorithm
  - The UI will help setup the environment including table size, coarse ball placement, and table condition information for the measurement algorithm
  - The accelerometer may be used with a low sample rate to assist in the algorithm including detecting the placement of the watch (bridge hand, cue hand, observer/ table) using simple and standard algorithms to correct for sound propagation, doppler, etc if necessary to maintain accuracy.
  - The algorithm should reject false positives and spurious spikes that do not correspond to actual cue ball impacts and ball speeds outside the expected range for a standard game of pool with human players
  - The core algorithm should be contained and reusable for other projects including embedded systems and other watch architectures, with minimal dependencies and clear interfaces
    - Secondary inputs such as accelerometer data should be optional components

### User Interface and User Experience
  - The user interface must adapt to different Pebble hardware and display configurations
  - The interface must consist of three primary view that displays: standby/listening, break summary, and table setup
  - Transition screens may be used for warnings, errors, and navigation
    - Warning and errors may include setup instructions, API errors, or connectivity issues
  - Navigation should include simple transition animations between screens (i.e., swipe/scroll) which feel natural in the Pebble ecosystem
    - Between "stripe" ball displays, the app may slide left or right (intuitive with the action) bringing in the new color when the color or screen changes
  - Styling should follow a "billiard ball" motif, generally dividing the display into horizontal thirds and circling key elements (such as "Ready" and "Break Speed") mimicking a "striped billiard ball"
    - On round displays, the whole screen should be a "striped ball"
    - In the center circle, a large "traditional billiard ball" font should be used
  - Primary app colors should be standard pool ball colors (yellow, blue, red, purple, orange, green, maroon, black) on color displays
    - The colors should be used consistently for different UI elements, such as highlighting key information and indicating game states. 
      - Blue, Purple, Orange may indicate neutral or informational states "including average or typical break speeds"
      - Green may indicate "good"/ready including "excellent break speed"
      - Yellow may indicate "fair"/warning including "fair break speed"
      - Maroon may indicate "poor" including "poor break speed"
      - Red may indicate "bad"/error including "miscues"
      - Black may be "transactional", intermediate states, disabled, etc
  - Black and white should use a black stripe to keep the motif as long as the display remains readable
#### Standby/Ready Screen
  - The app should start in the standby/ready screen
  - This screen shall display ready when when the microphones is active and the app is ready to detect breaks
  - The screen should give simple messages when not ready as appropriate such as:
    - "Standby"
    - "Loading"
    - "Calibrating"
    - "Error"
    - "Permission denied"
    - "Connectivity issues"
  - The center element should be a prominent single letter ("R" for ready, "S" for standby, "E" for error, "L" for loading, "C" for calibrating, etc)
    - to the left, a small label indicating the current state (e.g., "Ready", "Error", "Loading", "Calibrating", etc")
    - The stripe color should reflect the current state (e.g., green for ready, red for error, yellow for loading or calibrating, etc)
  - The basic configuration should be placed near the associated button in small text (e.g. "7-Foot"/"8-Foot"/"9-Foot" near top button for table setup, "rail"/"left"/"center"/"right" near the select button for left/right placement, and "Head String"/"1st Diamond"/"Rail" near the bottom button for front/back placement)
  - This app should keep a small clock near the top of the display, honoring the user's preferred time format (12-hour or 24-hour)
  - Flicking the wrist (using SDK gesture detection) should toggle between standby (mic disabled) and ready
  - The last successful break speed should be displayed below the center stripe in small text. This line should be hidden if no break has been detected
  - Small text should say "Flick wrist to begin" when the app is not ready, but is capable of becoming ready (e.g., standby mode)
    - Flick gestures may be disabled in the phone app settings, in this case "Hold select button to begin" should be displayed instead
    - If the app is not ready due to an error or missing permission, appropriate messages should be displayed instead of the flick/hold instructions
    - If the app is ready, this text should be hidden to reduce clutter

#### Break Speed Display
  - A two-digit break speed should be displayed prominently in the center circle after a break is detected
    - If below 10mph, a single digit should be centered
    - If above 99mph (likely an error), the display should show "99"
    - If indeterminate, the display should show "--"
    - The unit should be a smaller label to the bottom-right of the break speed number within the "stripe"
  - The strip color of the break speed should indicate the quality of the break (e.g., blue/orange/purple for neutral (randomized), green for excellent, yellow for below-average, maroon for poor, red for miscue, black for indeterminate)
    - "skill level" should be selectable in the phone app, allowing the user to indicate their proficiency (e.g., beginner, intermediate, advanced, professional) using community accepted benchmarks for the skill level. "the target break speed should be hinted in the phone app interface based on the selected skill level.
    - A manual setting should also be available which exposes additional options to set the thresholds explicitly(thresholds hidden when a skill level is selected)
  - The top and bottom regions may provide session statistics including average break speed, highest/lowest break speed, and total number of breaks and miscues
  - The display unit should be selectable between "MPH" and "km/h" in the phone app ("MPH" being the default)
  - When a break is detected, the break speed display should become active, a short vibration should be triggered, and the backlight should come on (honoring OS configuration)
  
#### Table Setup Display
  - The table setup display should allow the user to configure the table layout and settings
  - This display should be styled as an american pool table instead of the "stripe ball" styling
    - On Rectangular screens, the table should be displayed with a top-down view filling the full screen
    - On Round screens, the table should be displayed with a top-down view fitting within the circular screen boundaries
      - The table should be rectangular, but not necessarily to scale proportionally to take full advantage of the available screen space
      - A neutral background color should be used outside the table
    - Round and Black and White displays may simplify the table rendering by removing detail, using high-contrast patterns or shades of gray to distinguish different elements of the table
    - Generally, the border should be a brown "wood" color with simple representations of the six pockets and standard diamonds
      - simple geometric shapes should be used to represent the pockets and diamonds, avoiding intricate details on small displays
    - Thin horizontal head and foot string lines should be drawn
    - A vertical "dimension" line should be drawn to indicate the length of the table (e.g. 7/8/9 Foot)
    - The table color should indicate the speed of the cloth (e.g., "traditional green" for standard, "professional blue" for fast, "classic maroon" for slow)
      - speed should be labeled with text or an icon indicating "standard", "fast", or "slow" near the table size. e.g. "Standard 9-Foot"
    - A static simple "8-ball" drawing rack should be displayed at the foot spot of the table (top of screen) 
      - This should be a simple representation with no numbers on the small, such as a solid black circle for the 8-ball and solid/striped colored circles for the other balls randomly placed (8 ball in-center, solid and stripe in opposite back corners as expected in a legal rack) and a simple "wood" triangle rack as the border.
      - Stripe balls should have "random" orientations, snap to Pebble iconography recommended angles
      - Balls do not need to be randomized on the fly, compile time randomization is sufficient
    - A white cue ball should be displayed in the "kitchen" of the table (bottom of screen) and moved around the screen as selected by the button interface
  - After a brief timeout or on the back button, the app should return to the ready screen

#### Navigation and Button Interface
  - On the standby/ready screen and table setup display, the navigation and button interface should setup the board
    - The ready screen should transition to the table setup display when the appropriate button is pressed
    - The top button should cycle through the available table sizes on short press and the table speed on long press
      - "Standard"/"Fast"/"Slow" should be the available speed options (standard being the default)
      - "7-Foot"/"8-Foot"/"9-Foot" should be the available table size options (8-Foot being the default)
    - The middle button should cycle through horizontal placement in 7 steps (left to right) on short press (center being the default)
      - i.e. Left rail, two intermediate positions, center, two intermediate positions, right rail
    - The bottom button should cycle through vertical placement in 5 steps (top to bottom) on short press (head string being the default)
      - i.e. Head string, one intermediate positions, center, one intermediate positions, head rail
    - Holding the center button on the standby/ready screen should toggle between ready and standby as well as a wrist flick
  - On the break speed screen, the buttons should be used to classify the break and return to the ready screen
    - The select button should be labeled "keep" as a good break so it is added to the session statistics
      - The app should provide visual feedback when a break is accepted (e.g., a brief color change or icon) and return to the ready screen
      - After a 15s timeout (app configurable) or the back button, the app should automatically accept and return to the ready screen if no action is taken
        - Indeterminate measurements may be discarded if timeout or back is pressed
    - The bottom button should be labeled "Miscue" so the user can indicate a miscue during the break and reject the value from session statistics
      - The app should provide visual feedback when a break is marked as a miscue (e.g., a brief color change or icon) and return to the ready screen
  
### Phone App
 - The standard Pebble phone app shall manage all advance configurations for the watch app
 - The phone app should not communicate with the watch more than necessary to preserve battery
 - Configuration should be implemented using the Clay infrastructure following Pebble ecosystem conventions

### Artwork
 - All new artwork should be created following [Pebble Iconography Style Guide](https://github.com/pebble-dev/iconography/blob/master/STYLE-GUIDE.md)
   - For publishing, SVG and full-res PNG images should be created
   - In app, bitmaps with color palates and PDC drawing files should be used as appropriate
   - A simple 8-ball rack should be generated to use as the app icon in various sizes and formats required by the Pebble App Store for publishing
    - The generated 8-ball rack should be visually clear and recognizable at small icon sizes, ensuring it remains legible and distinct on all supported Pebble devices
      - The rack should be a legal rack with 8 ball in center and stripe/solid in corners
    - Stripes and number orientation should be randomized appropriately (consider Pebble Iconography, especially suggested angles)
    - Numbers may be omitted on the balls in the icon if they are too small to be legible, prioritizing visual clarity over strict accuracy
    - The tip of the triangle should be clearly defined and point towards the bottom of the icon, maintaining the visual integrity of the rack
    - The background should be a "traditional green felt" in color for the app store
    - The menu icon should be a simple black and white design, ensuring clarity and recognizability at small sizes with transparent background
 - Standard Pebble system iconography should be used where appropriate
 - All reused artwork must be from the creative commons with proper attributions and following licensing requirements
 - System fonts are preferred

### Localization
 - This app shall be initially implemented in United States English, however standard Pebble localization infrastructure must be used to allow additional localizations to be added
 - Standard Pebble ecosystem terminology shall be used where appropriate for watch operations
 - Billiard Congress of America (BCA) and American Poolplayers Association (APA) specifications shall be used as reference for table dimensions, rules, and terminology
  - BCA shall take priority over APA when there is a conflict between the two specifications for minor details, or selectable in phone app if drastically different
 - Otherwise, all documentation and app text shall be written with a formal and professional tone

### Infrastructure
 - GitHub workflows shall be created and maintained for build, test, and publishing requirements
 - Pull requests shall be gated on a successful build and sanity test suite
 - Release shall be tag based and publishing shall be gated on a successful build, sanity, and comprehensive testing
 - Publishing must automate screenshots assets for all supported hardware and display configurations to be used in the Pebble App Store
 - Test cases should be deterministic and be run both in a GitHub workflow and locally in a typical Linux environment without use of any AI tools
 - Bulk testing may be achieved using cross-compiled integrated unit tests
 - An emulator based test component should be utilized for key interface testing
 - A debug build variant should be maintained to facilitate development and troubleshooting, including additional logging and diagnostic capabilities with separate UUID to install side-by-side with release variant
 - Pebble Manifest v2 should be used including permissions as appropriate
  - Graceful handling of missing or insufficient permissions should be implemented
 - A README.md file shall be maintained with an overview of the application, setup instructions, and usage guidelines focused on a human reader to quickly understand and use the application. DESIGN.md and additional documentation shall capture the full design and implementation details for developers.
 - An AGENTS.md file shall be maintained for efficient development, building, testing, and debugging of this application with AI assistance

### Coding Style
 - This application must be implemented with well documented and commented human-readable code
 - This application must be modular and reusable in design
 - This application should generally follow coding style and guidelines established by the Pebble SDK
 - The code must not be over-engineered. The minimum required code to provide the required functionality should be implemented

## Resources
 - The [Pebble PushTo Tool](https://github.com/ewsandor/Pebble-PushTo-Tool) and [Pebble Chess Viewer](https://github.com/ewsandor/Pebble-Chess-Viewer) have been developed by the same author. This app should be referenced for styling, workflows, and lessons learned. Design points and infrastructures, may be freely lifted and adapted from this specific app.

## Future Enhancements
The following enhancements are considered in the design for future application enhancements, but are not to be implemented or fully designed at this stage
 - Support for additional and regional billiard tables and rule sets such as snooker, carom, and other variations
 - Storing long-term statistics and performance data, possibly with external training applications
 - Statistics for multiple players either in a back-and-forth or "coach" mode