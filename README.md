# Development of an automotive restbus for CAN based on AUTOSAR r4.1
For the development of an embedded software for a modern ECU (electronic control unit) in the
automotive industry, it is often necessary to connect these ECUs with a fully functional
communication bus. This enables the user to test and further develop these units under real
conditions. However, a fully operative communication bus with hundreds of ECUs is expansive and
often not available due to the early state in the developmental process of the total system. To
provide an equal system that can handle all the needed functions and information a restbus
simulation is required. There are configuration and test systems available but they are expensive and
complicated to handle. Therefore, it is necessary to engineer a more reliable, configurable and cost
effective solution for testing an ECU.

Tasks to be completed in this thesis:
- choose and setup a CAN/CAN­FD compatible interface
- create a web­based user interface to control and configure the system
- handle the arbitrary data on the CAN bus based on the AUTOSAR configuration file
- optimize file and configuration handling compared to a previous thesis
- provide handling of encrypted services on the CAN bus
- integrate a control interface for automated tests
- setup the complete restbus system on a Linux based single­board computer (SBC)


# compile RSS tools
    cd can-utils/
    make clean
    make

# the shared library sources can be found under
    cd libfunc/
