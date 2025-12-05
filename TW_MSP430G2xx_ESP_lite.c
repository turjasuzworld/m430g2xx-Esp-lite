/*
 * TW_MSP430G2xx_ESP.c
 *
 *  Created on: May 25, 2020
 *      Author: Turjasu
 */
#include <TW_MSP430G2xx_ESP_lite.h>


/*
 *  Variables
 */

volatile                          unsigned char           _MdmBuffer[_bufferMax];
                                  uint8_t                 _MdmCbDataParsed[_parseBufferMax];
                                                          //_MdmStatus[80],        // Global MBuffer to store the modem replies. Define in your required C/CPP files/classes
                                                          //_MdmHTTPBuff[_bufferMax],
                                                          //_MdmIPAddr[16] = {NULL};
//                                  unsigned char           _APpassword[30]="TM#4C1294NCPDTI3",
//                                                          _APname[30]="TurjasuzWorldAP8";//INTIALIZED VALUE, CHECK FOR THIS
volatile                          unsigned int            _MdmBuffCnt = 0;
                                  char                    *temp_mdm = NULL;






/* Configure the ports ONLY FOR THE USCIA0
 * P3.4 = USCIA0TXD
 * P3.5 = USCIA0RXD
 * IF THE BOARD USES OTHER USCIAx MODULE, PLEASE MODIFY THE
 * INSTRUCTIONS ACCORDINGLY
 *
 * TW PRODUCTS WILL ALWAYS USE USCIA0 = P3.4 & 3.5 FOR MODEM
 * COMMUNICATIONS
 *
 */

void (*espReply_callback)(uint8_t*,uint8_t*) = 0;

//Function to register the callback: (void (*callback)())
void register_esp01_callback(void (*callback)(uint8_t*,uint8_t*)) {
        espReply_callback = callback;
}


void    parseEsp01_TCP_Client_Reply(uint8_t* stringToRespond, uint8_t* parseBuff) {

    volatile unsigned char*   pToStr = NULL;
    pToStr = strstr((const char*)_MdmBuffer,"+IPD");
    if(pToStr != NULL) {
                SendDataToESP("AT+CIPSEND=0,12\r\n");
                __delay_cycles(_OSC_FREQ_*2);
                SendDataToESP("Enjoy Life \n");
                __delay_cycles(_OSC_FREQ_*5);
        __no_operation();
    }

}
esp8266StateMachines ESP_PinSetup(void)
{
    esp8266StateMachines esp8266StateMachines;
    _ESP_PORT_DIR |= _ESP_RST;
    _ESP_PORT_OUT &= ~_ESP_RST; // keep ESP in Reset state
    esp8266StateMachines = _E8266_PWR_UP;
    return esp8266StateMachines;
}

/**
 * @brief mdmReplySearch: Searches for a given string in
 * another string and waits for a timeout upto mentioned
 * time in seconds
 *
 * Before this AP: Nothing specific.
 *
 * @param _buff : point to buffer space
 * @param compStr : string to compare
 * @param t_out : string to compare
 *
 * @return char* to where the string is found
 */
char*       mdmReplySearch(const char* _buff, const char* compStr, uint8_t t_out)
{
    char* temp_res = NULL;
    static uint8_t  timeout;
    timeout = t_out;
    while((temp_res == NULL)&&(timeout>0))
    {
        _delay_cycles(_OSC_FREQ_);
        temp_res = strstr(_buff, compStr);
        timeout--;
    }
    //if(timeout == 0) temp_res = "Timeout";
    return temp_res;

}

/**
 * @brief esp_Control_Init: initializes the ESP-01 module with connected PINS
 * over the UART.This api can only be called by the internal apis and send params
 * to simply Turn ON ESP/ Turn OFF or RESET
 *
 * Before this API, you must call the ConfigureEspUART API.
 *
 * @param struct configEspPort_USCI* espCfg --> Pointer to configuration structure.
 * @return esp8266StateMachines state of the module.
 */
    esp_Control_Init(struct configEspPort_USCI* espCfg)
{
    int resendCtr = 0, espPwrUpSuccessRetryCtr = 3;
    char* reply = NULL;
    while((espCfg->currentState != _E8266_PWR_UP_SUCCESS)&&(espPwrUpSuccessRetryCtr > 0))
    {

        switch (espCfg->requestedState) {

        case _E8266_PWR_UP:

            //espCfg->currentState = _E8266_PWR_UP;
            if(espCfg->currentState == _E8266_PWR_DN)
            {
                *( espCfg->ESP_EN_PSEL) &= ~(espCfg->ESP_EN_PIN + espCfg->ESP_RST_PIN);
                *( espCfg->ESP_EN_PDIR) |= espCfg->ESP_EN_PIN ;
                *( espCfg->ESP_RST_PDIR) |= espCfg->ESP_RST_PIN ;
                *( espCfg->ESP_EN_POUT) |= espCfg->ESP_EN_PIN ;
                *( espCfg->ESP_RST_POUT) |= espCfg->ESP_RST_PIN ;
                __delay_cycles(_OSC_FREQ_*10);   // collect ready crap of ESP01
            }

            // Check if module has powered up
            //FlushEspBuff(_bufferMax);
            resendCtr = 3;
            do {
                SendDataToESP("AT\r\n");
                __delay_cycles(_OSC_FREQ_*3);
                reply = mdmReplySearch((const char*)_MdmBuffer, "AT\r\n\r\nOK\r\n", 3);
                resendCtr--;
                if ((resendCtr == 0)&&( NULL == reply )) {
                    espCfg->requestedState = _E8266_PWR_RST;
                }
                if ( 'A' == *reply ){
                    espCfg->currentState = _E8266_PWR_UP_SUCCESS;
                }
            } while (( NULL == reply )&&(resendCtr > 0));

            break;

        case _E8266_PWR_RST:

            *( espCfg->ESP_RST_POUT) &= ~(espCfg->ESP_RST_PIN) ;
            __delay_cycles(_OSC_FREQ_*2);
            *( espCfg->ESP_RST_POUT) |= espCfg->ESP_RST_PIN ;
            __delay_cycles(_OSC_FREQ_*3);
            // ESP01 reboot management
            espCfg->currentState = _E8266_PWR_RST;
            espPwrUpSuccessRetryCtr = 0; // makes go out of loop incase of power down and reset

            break;

        case _E8266_PWR_DN:

            *( espCfg->ESP_EN_POUT) &= ~(espCfg->ESP_EN_PIN) ;
            __delay_cycles(_OSC_FREQ_*2);
            *( espCfg->ESP_RST_POUT) &= ~(espCfg->ESP_RST_PIN) ;
            __delay_cycles(_OSC_FREQ_*3);
            espCfg->currentState = _E8266_PWR_DN;
            espPwrUpSuccessRetryCtr = 0; // makes go out of loop incase of power down and reset

            break;

        default:
            break;
        }
        espPwrUpSuccessRetryCtr--;
        if((espPwrUpSuccessRetryCtr == 0)&&(espCfg->requestedState == _E8266_PWR_UP_SUCCESS))
        {
            espCfg->currentState = _E8266_UNKNOWN_FAILURE;
        }
    }

}

///*
// *  Functions to control ESP8266
// */

esp8266StateMachines moduleInitDiag(esp8266StateMachines currState)
{
    esp8266StateMachines state = currState;

    return state;

}

/*
 * BaaudRate = 115200.
 * Oversampling is off. please read datasheet before pushing values
 * volatile            unsigned char*      ESP_PSEL;
            volatile            unsigned char*      ESP_PSEL2;
            volatile            unsigned char*      ESP_EN_PDIR;
            volatile            unsigned char*      ESP_EN_POUT;
            volatile            unsigned char*      ESP_RST_PDIR;
            volatile            unsigned char*      ESP_RST_POUT;
            const               unsigned short      ESP_RX_PIN;
            const               unsigned short      ESP_TX_PIN;
            const               unsigned short      ESP_EN_PIN;
            const               unsigned short      ESP_RST_PIN;
            const               uint32_t             systemFreq;
            const               uint32_t             ESP_comm_baudRate;
            const               bool                interrupt_enabled;
            char*               _MdmIPAddr;

    Return 0 = Success
    Return 127 = Module Failure
    Return 255 = Power Down
 */
uint8_t ConfigureEspUART(struct configEspPort_USCI* espCfg)
{
    /*
     * Set the Pins for UART config
     * Please note that  espCfg->ESP_PSEL will access the
     * secific memory of the object which is initialized
     * in main with the struct configEspPort_USCI. That
     * will point to some SFR register. So our goal is
     * to write pin's bits values inside that SFR and not
     * the object memory location. That is why we need to
     * again de-reference it as *( espCfg->ESP_PSEL)
     */

   *( espCfg->ESP_PSEL) |= (espCfg->ESP_RX_PIN + espCfg->ESP_TX_PIN);
   *( espCfg->ESP_PSEL2) |= (espCfg->ESP_RX_PIN + espCfg->ESP_TX_PIN);
     UCA0CTL1 |= UCSWRST;                     // **Reset USCI state machine**
//     _ESP_PORT_SEL |= (_ESP_UART_RX + _ESP_UART_TX);                             // P3.4,5 = USCI_A0 TXD/RXD
//     _ESP_PORT_SEL2 |= (_ESP_UART_RX + _ESP_UART_TX);
     UCA0CTL1 |= UCSSEL_2;                     // SMCLK
     // Configure the baudrate values
     volatile float baudRate_N = (float)espCfg->systemFreq/(float)espCfg->ESP_comm_baudRate;
     uint16_t N_wholeNum = (uint16_t)baudRate_N;
     volatile float N_decimal = (baudRate_N - (float)N_wholeNum)*8; // refer userguide
     uint8_t modulation_factor = (uint8_t)N_decimal;
     switch (espCfg->ESP_comm_baudRate)                             // Default BR is 9600, if not mentioned
     {
       case 9600:
           UCA0BR0 = 104;                            // 1MHz 9600 = 104, 115200 = 8
           UCA0BR1 = 0;                              // 1MHz 9600
           UCA0MCTL |= UCBRS_1;              // cpu @ 1mhz, BAUD @ 115200
           break;
       case 115200:
           UCA0BR0 = N_wholeNum%256;                            // 1MHz 9600 = 104, 115200 = 8
           UCA0BR1 = N_wholeNum/256;                              // 1MHz 9600
           UCA0MCTL |= modulation_factor << 1;              // left shifted by 1 due to registor layout, see userguide
           break;

       default:
           UCA0BR0 = 104;                            // 1MHz 9600 = 104, 115200 = 8
           UCA0BR1 = 0;                              // 1MHz 9600
           UCA0MCTL |= UCBRS_1;              // cpu @ 1mhz, BAUD @ 115200
           break;
   }
     UCA0CTL1 &= ~UCSWRST;                     // **Initialize USCI state machine**
//
     if (espCfg->_interrupt_enabled)
     {
         IE2 |= UCA0RXIE;                         // Enable USCI_A0 RX interrupt
     }
     else
     {
         IE2 &= ~(UCA0TXIE + UCA0RXIE);                         // Enable USCI_A0 RX interrupt
     }

     esp_Control_Init(espCfg);

     if(espCfg->currentState == _E8266_PWR_UP_SUCCESS) return 0;
     else if(espCfg->requestedState == espCfg->currentState) return 0;
     else return 255;

//     if (espCfg->currentState == _E8266_PWR_UP_SUCCESS) return 0;
//     else if (espCfg->currentState == _E8266_PWR_DN) return 255;
//     else if ((espCfg->currentState == _E8266_UNKNOWN_FAILURE)&&(espCfg->requestedState == _UNKNOWN)) return 127;
}

/*
 * Setup the ESP01 as TCP Server
 * using the AT commands. TCP/IP stack managed by ESP01
 */
void                enable_Esp_TCP_Server(struct configEspPort_USCI* pEspStateMachine)
{
    int resendCtr = 0;
    char* reply = NULL;
    if ((pEspStateMachine->currentState == _E8266_PWR_UP_SUCCESS)&&(pEspStateMachine->requestedState ==_E8266_TCP_SERVER_MULTICONNECT ))
    {
        resendCtr = 3;
        do {
            SendDataToESP("AT+CWMODE=2\r\n");
            reply = mdmReplySearch((const char*)_MdmBuffer, "AT+CWMODE=2\r\n\r\nOK\r\n", 10);
            resendCtr--;
            if ((resendCtr == 0)&&( NULL == reply )) {
                pEspStateMachine->currentState = _E8266_TCP_SERVER_MULTICONNECT_FAIL;
                return;
            }
//          This Part may be implemented in a higher memory footprint MCU
//            if ( 'A' == *reply ){
//
//            }
        } while (( NULL == reply )&&(resendCtr > 0));




        resendCtr = 3;
        do {
            // AT+CWSAP can't be full verified in small mem footprint MCU, needs str concat, can be used in larger MCU
            SendDataToESP("AT+CWSAP=\"");
            SendDataToESP(pEspStateMachine->pESP_AP_SSID);
            SendDataToESP("\",\"");
            SendDataToESP(pEspStateMachine->pESP_AP_PWD);
            SendDataToESP("\",6,3\r\n");
            reply = mdmReplySearch((const char*)_MdmBuffer, "OK\r\n", 10);
            resendCtr--;
            if ((resendCtr == 0)&&( NULL == reply )) {
                pEspStateMachine->currentState = _E8266_TCP_SERVER_MULTICONNECT_FAIL;
                return;
            }
//          This Part may be implemented in a higher memory footprint MCU
//            if ( 'A' == *reply ){
//
//            }
        } while (( NULL == reply )&&(resendCtr > 0));

        resendCtr = 3;
        do {
            SendDataToESP("AT+CIPMUX=1\r\n");
            reply = mdmReplySearch((const char*)_MdmBuffer, "AT+CIPMUX=1\r\n\r\nOK\r\n", 10);
            resendCtr--;
            if ((resendCtr == 0)&&( NULL == reply )) {
                pEspStateMachine->currentState = _E8266_TCP_SERVER_MULTICONNECT_FAIL;
                return;
            }
//          This Part may be implemented in a higher memory footprint MCU
//            if ( 'A' == *reply ){
//
//            }
        } while (( NULL == reply )&&(resendCtr > 0));


        resendCtr = 3;
        do {
            // AT+CIPSERVER can't be full verified in small mem footprint MCU, needs str concat, can be used in larger MCU
            SendDataToESP("AT+CIPSERVER=1,");// default port 333"
            SendDataToESP(pEspStateMachine->pESP_AP_PORT);
            SendDataToESP("\r\n");
            reply = mdmReplySearch((const char*)_MdmBuffer, "OK\r\n", 10);
            resendCtr--;
            if ((resendCtr == 0)&&( NULL == reply )) {
                pEspStateMachine->currentState = _E8266_TCP_SERVER_MULTICONNECT_FAIL;
                return;
            }
//          This Part may be implemented in a higher memory footprint MCU
//            if ( 'A' == *reply ){
//
//            }
        } while (( NULL == reply )&&(resendCtr > 0));

        pEspStateMachine->currentState = _E8266_TCP_SERVER_MULTICONNECT_SUCCESS;

        FlushEspBuff(150);// Just calls function clearbuff and resets the buffer pointer
    }
}

/*
 * Setup the ESP01 as TCP Client (single connection)
 * using the AT commands. TCP/IP stack managed by ESP01
 */
void                enable_Esp_TCP_Client(struct configEspPort_USCI* pEspStateMachine)
{
    int resendCtr = 0;
    char* reply = NULL;
    if (((pEspStateMachine->currentState == _E8266_PWR_UP_SUCCESS)||(pEspStateMachine->currentState == _E8266_INIT_SUCCESS))
          &&(pEspStateMachine->requestedState ==_E8266_TCP_CLIENT_CONNECT_SUCCESS ))
    {
        resendCtr = 3;
        do {
            SendDataToESP("AT+CWMODE=1\r\n");
            _delay_cycles(_OSC_FREQ_*1); // These delays are arbitrary and may needed to be optimized
#if ESP_Mdm_Rply_Compare_Needed
            reply = mdmReplySearch((const char*)_MdmBuffer, "AT+CWMODE=1\r\n\r\nOK\r\n", 10);
            resendCtr--;
            if ((resendCtr == 0)&&( NULL == reply )) {
                pEspStateMachine->currentState = _E8266_TCP_CLIENT_CWMODE_FAIL;
                return;
            }
//          This Part may be implemented in a higher memory footprint MCU
//            if ( 'A' == *reply ){
//
//            }

        } while (( NULL == reply )&&(resendCtr > 0));
#else
        } while (0);
#endif

        FlushEspBuff(_bufferMax);


        resendCtr = 3;
        do {
            // AT+CWSAP can't be full verified in small mem footprint MCU, needs str concat, can be used in larger MCU
            SendDataToESP("AT+CWJAP=\"");
            SendDataToESP(pEspStateMachine->pESP_AP_SSID);
            SendDataToESP("\",\"");
            SendDataToESP(pEspStateMachine->pESP_AP_PWD);
            SendDataToESP("\"\r\n");
            _delay_cycles(_OSC_FREQ_*2);
#if ESP_Mdm_Rply_Compare_Needed
            reply = mdmReplySearch((const char*)_MdmBuffer, "OK\r\n", 10);
            resendCtr--;
            if ((resendCtr == 0)&&( NULL == reply )) {
                pEspStateMachine->currentState = _E8266_TCP_CLIENT_FAIL;
                return;
            }
//          This Part may be implemented in a higher memory footprint MCU
//            if ( 'A' == *reply ){
//
//            }
        } while (( NULL == reply )&&(resendCtr > 0));
#else
        } while (0);
#endif

        //FlushEspBuff(_bufferMax);

        resendCtr = 3;////// Validity of Reply is not needed as sometimes it can lead to more stack usage,
                      ////// use this for higher memory footprint MCUs
//        do {
            SendDataToESP("AT+CIFSR\r\n");
            _delay_cycles(_OSC_FREQ_*5);
#if ESP_Mdm_Rply_Compare_Needed
//            reply = mdmReplySearch((const char*)_MdmBuffer, "AT+CIFSR\r\n\r\nOK\r\n", 10);
//            resendCtr--;
//            if ((resendCtr == 0)&&( NULL == reply )) {
//                pEspStateMachine->currentState = _E8266_WIFI_RCV_IP_FAIL;
//                return;
//            }
//          This Part may be implemented in a higher memory footprint MCU
//            if ( 'A' == *reply ){
//
//            }
//        } while (( NULL == reply )&&(resendCtr > 0));
#endif
        char* pStr = NULL;
        char* pIPStr = NULL;
        pStr = strstr(_MdmBuffer, "STAIP");
        pIPStr = &pEspStateMachine->pESP_REMOTE_STATION_IP[0];
        if(pStr)
        {
            pStr += 7;
            while(*pStr != '"')
            {
                *pIPStr = *pStr;
                pIPStr++;
                pStr++;
            }
            *pIPStr = '\0';
            //strncpy(pEspStateMachine->pESP_REMOTE_STATION_IP, pStr, n)
        }
        FlushEspBuff(_bufferMax);

        // Parse out the IP address and save to structure


        resendCtr = 3;
        do {
            // AT+CIPSERVER can't be full verified in small mem footprint MCU, needs str concat, can be used in larger MCU
            SendDataToESP("AT+CIPSTART=\"TCP\",\"");
            SendDataToESP(pEspStateMachine->pESP_REMOTE_SERVER_IP);
            SendDataToESP("\",");
            SendDataToESP(pEspStateMachine->pESP_AP_PORT);
            SendDataToESP("\r\n");
            _delay_cycles(_OSC_FREQ_*2); // This delay is arbitrary.. varies from system to system. For LOW POWER use timer based LPMs
#if ESP_Mdm_Rply_Compare_Needed
            reply = mdmReplySearch((const char*)_MdmBuffer, "OK\r\n", 10);
            resendCtr--;
            if ((resendCtr == 0)&&( NULL == reply )) {
                pEspStateMachine->currentState = _E8266_TCP_CLIENT_CONNECT_FAIL;
                return;
            }

//          This Part may be implemented in a higher memory footprint MCU
//            if ( 'A' == *reply ){
//
//            }
        } while (( NULL == reply )&&(resendCtr > 0));
#else
        } while (0);
#endif

#if _PASSTHRU_MODE
        resendCtr = 3;
        do {
            // AT+CIPMODE=1 sets the UART-WiFi transmission mode
            SendDataToESP("AT+CIPMODE=1\r\n");
            _delay_cycles(_OSC_FREQ_*2); // This delay is arbitrary.. varies from system to system. For LOW POWER use timer based LPMs
#if ESP_Mdm_Rply_Compare_Needed
            reply = mdmReplySearch((const char*)_MdmBuffer, "OK\r\n", 10);
            resendCtr--;
            if ((resendCtr == 0)&&( NULL == reply )) {
                pEspStateMachine->currentState = _E8266_WIFI_PASSTHRU_MODE_FAIL;
                return;
            }

//          This Part may be implemented in a higher memory footprint MCU
//            if ( 'A' == *reply ){
//
//            }
        } while (( NULL == reply )&&(resendCtr > 0));
#else
        } while (0);
#endif
#endif

        pEspStateMachine->currentState = _E8266_TCP_CLIENT_CONNECT_SUCCESS;

        FlushEspBuff(_bufferMax);// Just calls function clearbuff and resets the buffer pointer
    }
}

/*
 * Removes & Closes the ESP01 as TCP Client (single connection)
 * using the AT commands. TCP/IP stack managed by ESP01
 */
void        disable_Esp_TCP_Client(struct configEspPort_USCI* pEspStateMachine)
{
    int resendCtr = 0;
    char* reply = NULL;

    FlushEspBuff(_bufferMax);
    resendCtr = 3;
    do {
        // AT+CWSAP can't be full verified in small mem footprint MCU, needs str concat, can be used in larger MCU
        SendDataToESP("AT+CIPCLOSE\r\n");
        _delay_cycles(_OSC_FREQ_*2);
#if ESP_Mdm_Rply_Compare_Needed
        reply = mdmReplySearch((const char*)_MdmBuffer, "CLOSED", 10);
        resendCtr--;
        if ((resendCtr == 0)&&( NULL == reply )) {
            pEspStateMachine->currentState = _E8266_TCP_CLIENT_CLOSE_FAIL;
            return;
        }

    } while (( NULL == reply )&&(resendCtr > 0));
#else
    } while (0);
#endif
        pEspStateMachine->currentState = _E8266_TCP_CLIENT_CLOSED;

}


/*  Send Data over TCP Client/Server Communication
 *  This only sends out raw data to server/client
 */
void    send_data_over_TCP(char* data_to_send, struct configEspPort_USCI* pEspStateMachine, uint8_t data_len)
{
    char* rply = NULL;
//    if((data_to_send != NULL)&&(pEspStateMachine != NULL))
//    {
        SendDataToESP("AT+CIPSEND=");
        if(data_len/100 > 0)
        {
           SendCharToESP((char)(data_len/100) + 0x30);
           SendCharToESP((char)((data_len%100)/10) + 0x30);
           SendCharToESP((char)((data_len%10) + 0x30));

        } else if(((data_len%100)/10) > 0)
        {
            SendCharToESP((char)((data_len%100)/10) + 0x30);
            SendCharToESP((char)((data_len%10) + 0x30));
        } else
        {
            SendCharToESP((char)((data_len%10) + 0x30));
        }
        SendDataToESP("\r\n");
        _delay_cycles(_OSC_FREQ_*2);
        rply = mdmReplySearch((const char*)_MdmBuffer, ">", 10);
        if(rply == NULL)
        {
            pEspStateMachine->currentState = _E8266_CIPSEND_ARROW_FAIL;
        }
        else
        {
            pEspStateMachine->currentState = _E8266_CIPSEND_ARROW_SUCCESS;
            SendDataToESP(data_to_send);
            rply = mdmReplySearch((const char*)_MdmBuffer, "SEND OK", 10);
            if(rply == NULL)
            {
                pEspStateMachine->currentState = _E8266_SEND_FAIL;
            } else
            {
                pEspStateMachine->currentState = _E8266_SEND_OK_RECVD;
            }

            __no_operation();
        }
//    }
}

/*
 * Searches for a non-string / null-ended string pattern in a buffer,
 * if found returns a pointer to it, else returns NULL
 */
char*  find_pattern_in_buff(char* buff, uint8_t buffLen, const char* pattern)
{
    uint8_t pattern_len = 0;
    int i;
    pattern_len = strlen(pattern);
    if((pattern_len == 0)||(buffLen < pattern_len))
    {
        return NULL;
    }
    for(i=0; i <= buffLen-pattern_len; ++i)
    {
        if(memcmp(&buff[i], pattern, pattern_len)==0)
        {
            return &buff[i];
        }
    }
    return NULL;
}

/*
 * Check ESP01 allocated buffer with the expected header +IPD / other format
 * and if found it will parse and store the data in the buffer pointed bt the
 * structure pointer ESP_InitTypeDef.pEspBuff
 */
//void    check_ESP_Buff_for_TCP_client_data(struct configEspPort_USCI* pEspObj)
//{
//    if ((pEspObj)&&(pEspObj->currentState == _E8266_TCP_SERVER_MULTICONNECT_SUCCESS))
//        {
//            unsigned char* pFoundParse = NULL;
//            pFoundParse = find_pattern_in_buff(pEspObj->pEspBuff, 150, "+IPD");
//            if(NULL != pFoundParse)
//            {
//                __no_operation();
//                pFoundParse += 10;
//                strncpy(pEspObj->pESPBuffParsedData, pFoundParse, 20);
//                SendDataToESP("AT+CIPSEND=0,33\r\n");
//                __delay_cycles(_OSC_FREQ_*2);
//                SendDataToESP("\nBRANON: Data Received & Parsed \n");
//                __delay_cycles(_OSC_FREQ_*5);
//                FlushEspBuff(150);
//
//            }
//        }
//
//}

/*
 *  Check if there is a message from TCP client with "+IPD"
 *  in the data buffer with Callback
 */
void check_ESP_Buff_for_TCP_client_data(struct configEspPort_USCI* pEspObj, void (*postFlushCallback)(struct configEspPort_USCI*))
{
    if ((pEspObj) && (pEspObj->currentState == _E8266_TCP_SERVER_MULTICONNECT_SUCCESS))
    {
        unsigned char* pFoundParse = NULL;
        pFoundParse = find_pattern_in_buff(pEspObj->pEspBuff, 150, "+IPD");

        if (NULL != pFoundParse)
        {
            __no_operation();
            pFoundParse += 10;
            strncpy(pEspObj->pESPBuffParsedData, pFoundParse, 20);

            SendDataToESP("AT+CIPSEND=0,33\r\n");
            __delay_cycles(_OSC_FREQ_*2);
            SendDataToESP("\nBRANON: Data Received & Parsed \n");
            __delay_cycles(_OSC_FREQ_*5);

            FlushEspBuff(_bufferMax);

            if (postFlushCallback)
                postFlushCallback(pEspObj);
        }
    }
}

/*
 *  Check if there is a message from TCP client with "+IPD"
 *  in the data buffer
 */
bool check_ESP_Buff_for_TCP_client_data_NO_CALLBACK(struct configEspPort_USCI* pEspObj)
{
    if ((pEspObj) && ((pEspObj->currentState == _E8266_SEND_OK_RECVD)||(pEspObj->currentState == _E8266_TCP_CLIENT_CONNECT_SUCCESS)))
    {
        unsigned char* pFoundParse = NULL;
        pFoundParse = find_pattern_in_buff(pEspObj->pEspBuff, _bufferMax, "+IPD");

        if (NULL != pFoundParse)
        {
            __no_operation();
            pFoundParse += 10;
            strncpy(pEspObj->pESPBuffParsedData, pFoundParse, _parseBufferMax);
            pEspObj->pESPBuffParsedData[_parseBufferMax-1] = '\0';
            SendDataToESP("AT+CIPSEND=14\r\n");
            __delay_cycles(_OSC_FREQ_*2);
            SendDataToESP("\nRU-HA:RCV OK\n");
            __delay_cycles(_OSC_FREQ_*5);

            FlushEspBuff(_bufferMax);
            return true;
        }
        else
        {
            return false;
        }
    }
}


/*
 *  Reset the buffer counter
 */
void    ClrEspBuff(void)
{
    if(_MdmBuffCnt>0)
        {
            unsigned int var;
            for (var = 0; var < _MdmBuffCnt; ++var)
            {
                _MdmBuffer[var]='\0';
            }
            _MdmBuffCnt = 0;
        }
}

void    FlushEspBuff(uint8_t count)
{
#if  FakeFlush
    uint8_t cnt;
    if(count <= 150)
    {
        for (cnt = 0; cnt < count; ++cnt) {
            _MdmBuffer[cnt]='\0';
        }
        _MdmBuffCnt = 0;
    }
#endif

}


/*
 *  Send String of data to modem by calling this Fn.
 */
void     SendDataToESP(const uint8_t* data)
{
//    uint8_t indx=0;

        ClrEspBuff();
        while(*data)
        {
            while (!(IFG2&UCA0TXIFG));             // USCI_A0 TX buffer ready?
            UCA0TXBUF = *data;                  // TX -> RXed character
            data++;
        }



}

/*
 *  Send single character data to modem
 */
void      SendCharToESP(unsigned char data)
{
        while (!(IFG2&UCA0TXIFG));             // USCI_A0 TX buffer ready?
        UCA0TXBUF = data;                  // TX -> RXed character
        //_delay_cycles(SystemFreq/100);

}




///////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
 *    Interrupt Vectors for the data acquired from modem
 */

/*
 *  UCA0 INTERRUPT
 */
 #if defined(__TI_COMPILER_VERSION__) || defined(__IAR_SYSTEMS_ICC__)
 #pragma vector=USCIAB0RX_VECTOR
 __interrupt void USCI0RX_ISR(void)
 #elif defined(__GNUC__)
 void __attribute__ ((interrupt(USCIAB0RX_VECTOR))) USCI0RX_ISR (void)
 #else
 #error Compiler not supported!
 #endif
 {
//   while (!(IFG2&UCA0TXIFG));                // USCI_A0 TX buffer ready?
//   UCA0TXBUF = UCA0RXBUF;                    // TX -> RXed character

     _MdmBuffer[_MdmBuffCnt] = UCA0RXBUF;                  // TX -> RXed character
     _MdmBuffCnt++;
     if(_MdmBuffCnt==_bufferMax) _MdmBuffCnt=0; // Added on 2 May 2020
#ifdef  ESP_UART_CB_NEEDED
     // Callback Processing //
     if((_MdmBuffer[_MdmBuffCnt]=='D')&&(_MdmBuffer[_MdmBuffCnt-1]=='P')&&(_MdmBuffer[_MdmBuffCnt-2]=='I')&&(_MdmBuffer[_MdmBuffCnt-3]=='+'))
        {
         __no_operation();
        }
//     if (espReply_callback) {
//         espReply_callback("+IPD",&_MdmCbDataParsed[0]);
//         //*adcIntrptSts = 2; // sets global flag as 2= done
//         __no_operation();
//     }
#endif
 }

