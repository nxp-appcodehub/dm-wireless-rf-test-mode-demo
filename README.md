# NXP Application Code Hub
[<img src="https://mcuxpresso.nxp.com/static/icon/nxp-logo-color.svg" width="100"/>](https://www.nxp.com)

## Wireless RFTM Application for Performance Testing of RW612 board
This software demonstrates a Custom Wireless RF Test Mode (RFTM) application running on an NXP development board.  <br />
Upon powering the board, it starts in Access Point (AP) mode, allowing configuration via a web interface.  <br />
Users can connect to the AP, enter configuration commands one at a time, and start RFTM mode for wireless testing.  <br />
The device logs results in flash memory, which can be retrieved later by reconnecting to the AP and using the provided "Read the Results" feature.  <br />
This example is useful for validating wireless performance, range, and stability in custom RF test scenarios. 

#### Boards: RD-RW612-BGA
#### Categories: Wireless Connectivity
#### Peripherals: Wi-Fi, Bluetooth
#### Toolchains: MCUXpresso IDE

## Table of Contents
1. [Software](#step1)
2. [Hardware](#step2)
3. [Setup](#step3)
4. [Results](#step4)
5. [FAQs](#step5) 
6. [Support](#step6)
7. [Release Notes](#step7)

## 1. Software<a name="step1"></a>
- [MCUXpresso 24.12 or newer](https://nxp.com/mcuxpresso)
- [SDK Version 25_06_00 for RD-RW612-BGA](https://mcuxpresso.nxp.com/en/select)

## 2. Hardware<a name="step2"></a>
- [RD-RW612-BGA](https://www.nxp.com/products/wireless-connectivity/wi-fi-plus-bluetooth-plus-802-15-4/wireless-mcu-with-integrated-tri-radio-1x1-wi-fi-6-plus-bluetooth-low-energy-5-4-802-15-4:RW612)  

![](images/RD_rw612.png)

## 3. Setup<a name="step3"></a>

### 3.1 Import Example
1. Open MCUXpresso IDE, in the Quick Start Panel, choose Import from Application Code Hub   

![](images/import_project_1.png)

2. Enter the demo name in the search bar.

![](images/import_project_2.png)

3. Click Copy GitHub link, MCUXpresso IDE will automatically retrieve project attributes, then click Next>.

![](images/import_project_3.png)

4. Select main branch and then click Next>, Select the MCUXpresso project, click Finish button to complete import.

![](images/import_project_4.png)


### 3.2 Build and flash
1. Connect a USB cable between the PC host and the MCU-Link port on the target board.

![](images/RD_rw612_debug_reset.png)

2. Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control 
3. Build the application.

 ![](images/Build_button.png)


4. Flash the program to the target board.

 ![](images/Debug_button.png)


5. Press the reset button.

6. Download controller FW according to the document SDK_XX_XX_XX\component\conn_fwloader\readme.txt.
### 3.3 Running the demo

1. Power On the Board

    Upon powering up, the device will automatically start in Access Point (AP) mode.


2. Connect to the Configuration Network

    On your peer device (e.g., phone or laptop), scan for available Wi-Fi networks and connect to:

    SSID: nxp_configuration_access_point

    Password: NXP0123456789


3. Access the Configuration Interface

    Open a web browser and navigate to:

    http://192.168.1.1/


4. Enter Configuration Commands (One at a Time)

    On the UI page:

    Locate the "Write Command" input field.

    Enter only one command at a time to configure RFTM mode.

    Click "Send Command" after each entry.

    Repeat this process for all required commands.

    Supported commands: 
    wlan-version

    wlan-mac
    
    wlan-set-rf-test-mode
    
    wlan-unset-rf-test-mode
    
    wlan-set-rf-tx-antenna <antenna>

    wlan-get-rf-tx-antenna
    
    wlan-set-rf-rx-antenna <antenna>

    wlan-get-rf-rx-antenna
    
    wlan-set-rf-band <band>

    wlan-get-rf-band
    
    wlan-set-rf-bandwidth <bandwidth>

    wlan-get-rf-bandwidth
    
    wlan-set-rf-channel <channel>

    wlan-get-rf-channel
    
    wlan-set-rf-radio-mode <radio_mode>

    wlan-get-rf-radio-mode
    
    wlan-set-rf-tx-power <tx_power> <modulation> <path_id>

    wlan-set-rf-tx-cont-mode <enable_tx> <cw_mode> <payload_pattern> <cs_mode> <act_sub_ch> <tx_rate>

    wlan-set-rf-tx-frame <start> <data_rate> <frame_pattern> <frame_len> <adjust_burst_sifs> <burst_sifs_in_us> <short_preamble> <act_sub_ch> <short_gi> <adv_coding> <tx_bf> <gf_mode> <stbc> <bssid>

    wlan-set-rf-trigger-frame-cfg <Enable_tx> <Standalone_hetb> <FRAME_CTRL_TYPE> <FRAME_CTRL_SUBTYPE> <FRAME_DURATION><TriggerType> <UlLen> <MoreTF> <CSRequired> <UlBw> <LTFType> <LTFMode><LTFSymbol> <UlSTBC> <LdpcESS> <
                                                                                                                                                                                                             
    wlan-set-rf-he-tb-tx <enable> <qnum> <aid> <axq_mu_timer> <tx_power>

    wlan-get-and-reset-rf-per
    
    wlan-set-rf-otp-mac-addr <mac_addr>

    wlan-get-rf-otp-mac-addr
    
    wlan-set-rf-otp-cal-data
    
    wlan-get-rf-otp-cal-data
    
    le_test.set_tx_power <TX power>

    le_test.tx_test <channel> <data_len> <pkt_payload> <phy>

    le_test.rx_test <channel> <phy> <modulation_index>



5. Command Response Handling

    If the command is valid, the response will be:

    status: <xxxxx> command accepted

    If the command is invalid or malformed, the response will be:

    status: Unknown or malformed command

![](images/ui_page.png)



6. Send 'per_calculate_int xx' command which will set PER measurement interval to xx seconds(e.g for 10 minutes enter 600 : "per_calculate_int 600").

7. Send 'pwr_reboot_minutes xx' command which will set device reboot interval to xx minutes.

8. Start RFTM Mode

    After entering all required commands:

    Click the "Start RFTM Mode" button.

    Check the debug log for "RFTM start triggered" message.

    ![](images/RFTM-triggered.png)

    Close the browser window.


9. Device Operation in RFTM Mode

    The device will:

    Exit AP mode.

    Enter RFTM mode.

    Begin storing logs in flash memory.



## 4. Results<a name="step4"></a>
    Once testing is complete:

    Reboot the device.

    Repeat steps 1 to 3 of section 3.3.

    Click the "Read the Results" button on ui.

    The logs will be displayed in the Command Result window.


![](images/ui_history.png)


## 5. FAQs<a name="step5"></a>

No FAQs have been identified for this project.


## 6. Support<a name="step6"></a>

No URL


#### Project Metadata

<!----- Boards ----->
[![Board badge](https://img.shields.io/badge/Board-RD&ndash;RW612&ndash;BGA-blue)]()

<!----- Categories ----->
[![Category badge](https://img.shields.io/badge/Category-WIRELESS%20CONNECTIVITY-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=wireless_connectivity)

<!----- Peripherals ----->
[![Peripheral badge](https://img.shields.io/badge/Peripheral-WI&ndash;FI-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=wifi)
[![Peripheral badge](https://img.shields.io/badge/Peripheral-BLUETOOTH-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=bluetooth)

<!----- Toolchains ----->
[![Toolchain badge](https://img.shields.io/badge/Toolchain-MCUXPRESSO%20IDE-orange)](https://mcuxpresso.nxp.com/appcodehub?toolchain=mcux)

Questions regarding the content/correctness of this example can be entered as Issues within this GitHub repository.

>**Warning**: For more general technical questions regarding NXP Microcontrollers and the difference in expected functionality, enter your questions on the [NXP Community Forum](https://community.nxp.com/)

[![Follow us on Youtube](https://img.shields.io/badge/Youtube-Follow%20us%20on%20Youtube-red.svg)](https://www.youtube.com/NXP_Semiconductors)
[![Follow us on LinkedIn](https://img.shields.io/badge/LinkedIn-Follow%20us%20on%20LinkedIn-blue.svg)](https://www.linkedin.com/company/nxp-semiconductors)
[![Follow us on Facebook](https://img.shields.io/badge/Facebook-Follow%20us%20on%20Facebook-blue.svg)](https://www.facebook.com/nxpsemi/)
[![Follow us on Twitter](https://img.shields.io/badge/X-Follow%20us%20on%20X-black.svg)](https://x.com/NXP)

## 7. Release Notes<a name="step7"></a>
| Version | Description / Update                           | Date                        |
|:-------:|------------------------------------------------|----------------------------:|
| 1.0     | Initial release on Application Code Hub        | Sep 18<sup>th</sup> 2025 |

<small>
<b>Trademarks and Service Marks</b>: There are a number of proprietary logos, service marks, trademarks, slogans and product designations ("Marks") found on this Site. By making the Marks available on this Site, NXP is not granting you a license to use them in any fashion. Access to this Site does not confer upon you any license to the Marks under any of NXP or any third party's intellectual property rights. While NXP encourages others to link to our URL, no NXP trademark or service mark may be used as a hyperlink without NXP’s prior written permission. The following Marks are the property of NXP. This list is not comprehensive; the absence of a Mark from the list does not constitute a waiver of intellectual property rights established by NXP in a Mark.
</small>
<br>
<small>
NXP, the NXP logo, NXP SECURE CONNECTIONS FOR A SMARTER WORLD, Airfast, Altivec, ByLink, CodeWarrior, ColdFire, ColdFire+, CoolFlux, CoolFlux DSP, DESFire, EdgeLock, EdgeScale, EdgeVerse, elQ, Embrace, Freescale, GreenChip, HITAG, ICODE and I-CODE, Immersiv3D, I2C-bus logo , JCOP, Kinetis, Layerscape, MagniV, Mantis, MCCI, MIFARE, MIFARE Classic, MIFARE FleX, MIFARE4Mobile, MIFARE Plus, MIFARE Ultralight, MiGLO, MOBILEGT, NTAG, PEG, Plus X, POR, PowerQUICC, Processor Expert, QorIQ, QorIQ Qonverge, RoadLink wordmark and logo, SafeAssure, SafeAssure logo , SmartLX, SmartMX, StarCore, Symphony, Tower, TriMedia, Trimension, UCODE, VortiQa, Vybrid are trademarks of NXP B.V. All other product or service names are the property of their respective owners. © 2021 NXP B.V.
</small>
