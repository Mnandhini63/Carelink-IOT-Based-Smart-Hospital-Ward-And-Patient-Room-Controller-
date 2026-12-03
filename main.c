#include <LPC21XX.H>
#include <stdio.h>
#include <string.h>

#include "4_bit.h"
#include "delay_millisecond.h"

/* ---------------- PIN DEFINITIONS ---------------- */

#define BED_LIGHT (1<<8)
#define FAN (1<<9)
#define NIGHT_LAMP (1<<10)
#define BUZZER (1<<11)

#define CALL_BUTTON (1<<18)

/* UART0 baud rate: 9600
   Assumes PCLK = 15 MHz */

#define UART_DIVISOR 97

/* ---------------- CLOUD DETAILS ---------------- */

/* Replace these with your Adafruit IO details */

#define AIO_USERNAME "YOUR_USERNAME"
#define AIO_KEY "YOUR_AIO_KEY"

#define SERVER "io.adafruit.com"

/* ---------------- GLOBAL VARIABLES ---------------- */

unsigned char response[1500];

unsigned char bed_state = 0;
unsigned char fan_state = 0;
unsigned char lamp_state = 0;
unsigned char buzzer_state = 0;

unsigned char old_button = 1;
unsigned char call_pending = 0;

/* ---------------- FUNCTION DECLARATIONS ---------------- */

void UART0_INIT(void);
void UART0_TX(unsigned char);
void UART0_STRING(unsigned char *);

void ESP_INIT(void);
void ESP_READ_RESPONSE(void);
unsigned char ESP_WAIT_PROMPT(void);

unsigned char ESP_HTTP(unsigned char *,
                       unsigned char *,
                       unsigned char *);

unsigned char CLOUD_READ(unsigned char *);
void CLOUD_WRITE(unsigned char *, unsigned char *);

void LCD_SHOW_STATUS(unsigned char *, unsigned char *);
void LCD_SCROLL_TITLE(void);

void BED_LIGHT_ON(void);
void BED_LIGHT_OFF(void);

void FAN_ON(void);
void FAN_OFF(void);

void NIGHT_LAMP_ON(void);
void NIGHT_LAMP_OFF(void);

void NURSE_CALL_ON(void);
void NURSE_CALL_OFF(void);

void PATIENT_CALL(void);
void CALL_ACKNOWLEDGED(void);

void CLOUD_CONTROL(void);
void BUTTON_CHECK(void);

/* ---------------- LCD DISPLAY ---------------- */

void LCD_SHOW_STATUS(unsigned char *line1,
                     unsigned char *line2)
{
    unsigned int i;

    LCD_COMMAND(0x01);
    delay_millisecond(2);

    LCD_COMMAND(0x80);

    for(i = 0; i < 16; i++)
    {
        if(line1[i] != '\0')
            LCD_DATA(line1[i]);
        else
            LCD_DATA(' ');
    }

    LCD_COMMAND(0xC0);

    for(i = 0; i < 16; i++)
    {
        if(line2[i] != '\0')
            LCD_DATA(line2[i]);
        else
            LCD_DATA(' ');
    }
}

/* ---------------- SCROLL PROJECT TITLE ---------------- */

void LCD_SCROLL_TITLE(void)
{
    unsigned char title[] =
    "CARELINK - IOT BASED SMART HOSPITAL WARD";

    unsigned int i, j;
    unsigned int length;

    length = strlen((char *)title);

    for(i = 0; i < length + 16; i++)
    {
        LCD_COMMAND(0x01);
        LCD_COMMAND(0x80);

        for(j = 0; j < 16; j++)
        {
            if((i+j) < length)
                LCD_DATA(title[i+j]);
            else
                LCD_DATA(' ');
        }

        LCD_COMMAND(0xC0);
        LCD_STRING("PATIENT CARE");

        delay_millisecond(250);
    }

    LCD_COMMAND(0x01);
}

/* ---------------- UART INITIALIZATION ---------------- */

void UART0_INIT(void)
{
    PINSEL0 |= 0x00000005;

    U0LCR = 0x83;

    U0DLL = UART_DIVISOR;
    U0DLM = 0x00;

    U0LCR = 0x03;
}

void UART0_TX(unsigned char data)
{
    while(!(U0LSR & 0x20));

    U0THR = data;
}

void UART0_STRING(unsigned char *str)
{
    while(*str)
    {
        UART0_TX(*str++);
    }
}

/* ---------------- ESP RESPONSE ---------------- */

void ESP_READ_RESPONSE(void)
{
    unsigned int i;
    unsigned int count;

    count = 0;

    delay_millisecond(1500);

    while(U0LSR & 0x01)
    {
        if(count < 1499)
        {
            response[count++] = U0RBR;
        }
        else
        {
            U0RBR;
        }
    }

    response[count] = '\0';

    for(i = count; i < 1500; i++)
    {
        response[i] = '\0';
    }
}

unsigned char ESP_WAIT_PROMPT(void)
{
    unsigned long timeout;

    timeout = 3000000;

    while(timeout--)
    {
        if(U0LSR & 0x01)
        {
            if(U0RBR == '>')
                return 1;
        }
    }

    return 0;
}

/* ---------------- ESP INITIALIZATION ---------------- */

void ESP_INIT(void)
{
    UART0_STRING("AT\r\n");
    ESP_READ_RESPONSE();

    UART0_STRING("ATE0\r\n");
    ESP_READ_RESPONSE();

    UART0_STRING("AT+CWMODE=1\r\n");
    ESP_READ_RESPONSE();

    /*
      Connect ESP-01 to your Wi-Fi.
      Replace WIFI_NAME and WIFI_PASSWORD.
    */

    UART0_STRING(
    "AT+CWJAP=\"WIFI_NAME\",\"WIFI_PASSWORD\"\r\n");

    ESP_READ_RESPONSE();

    LCD_SHOW_STATUS("ESP INITIALIZED",
                    "CHECK WIFI");
}

/* ---------------- HTTP COMMUNICATION ---------------- */

/*
  Prototype HTTP implementation using TCP port 80.

  Verify that your ESP AT firmware and Adafruit IO
  account support this connection. Adafruit IO may
  require HTTPS, which needs SSL-capable ESP firmware.
*/

unsigned char ESP_HTTP(unsigned char *method,
                       unsigned char *feed,
                       unsigned char *value)
{
    unsigned char request[900];
    unsigned char command[100];
    unsigned char body[100];

    unsigned int length;

    /* Close previous connection */

    UART0_STRING("AT+CIPCLOSE\r\n");
    delay_millisecond(500);

    /* Start TCP connection */

    sprintf((char *)command,
            "AT+CIPSTART=\"TCP\",\"%s\",80\r\n",
            SERVER);

    UART0_STRING(command);

    ESP_READ_RESPONSE();

    if(strstr((char *)response, "ERROR") != NULL)
        return 0;

    if(strcmp((char *)method, "GET") == 0)
    {
        sprintf((char *)request,
        "GET /api/v2/%s/feeds/%s/data/last HTTP/1.1\r\n"
        "Host: %s\r\n"
        "X-AIO-Key: %s\r\n"
        "Connection: close\r\n\r\n",
        AIO_USERNAME, feed, SERVER, AIO_KEY);
    }
    else
    {
        sprintf((char *)body,
                "{\"value\":\"%s\"}", value);

        sprintf((char *)request,
        "POST /api/v2/%s/feeds/%s/data HTTP/1.1\r\n"
        "Host: %s\r\n"
        "X-AIO-Key: %s\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n\r\n%s",
        AIO_USERNAME, feed, SERVER, AIO_KEY,
        strlen((char *)body), body);
    }

    length = strlen((char *)request);

    sprintf((char *)command,
            "AT+CIPSEND=%d\r\n", length);

    UART0_STRING(command);

    if(ESP_WAIT_PROMPT() == 0)
        return 0;

    UART0_STRING(request);

    ESP_READ_RESPONSE();

    UART0_STRING("AT+CIPCLOSE\r\n");

    return 1;
}

/* ---------------- READ CLOUD FEED ---------------- */

unsigned char CLOUD_READ(unsigned char *feed)
{
    unsigned char result;

    result = 0;

    if(ESP_HTTP("GET", feed, "") == 0)
        return 0;

    if(strstr((char *)response, "\"value\":\"1\"") != NULL ||
       strstr((char *)response, "\"value\": \"1\"") != NULL)
    {
        result = 1;
    }

    return result;
}

/* ---------------- SEND DATA TO CLOUD ---------------- */

void CLOUD_WRITE(unsigned char *feed,
                 unsigned char *value)
{
    ESP_HTTP("POST", feed, value);
}

/* ---------------- BED LIGHT ---------------- */

void BED_LIGHT_ON(void)
{
    IOSET0 = BED_LIGHT;

    bed_state = 1;

    LCD_SHOW_STATUS("BED LIGHT: ON",
                    "LIGHT ACTIVATED");
}

void BED_LIGHT_OFF(void)
{
    IOCLR0 = BED_LIGHT;

    bed_state = 0;

    LCD_SHOW_STATUS("BED LIGHT: OFF",
                    "LIGHT DEACTIVATED");
}

/* ---------------- FAN ---------------- */

void FAN_ON(void)
{
    IOSET0 = FAN;

    fan_state = 1;

    LCD_SHOW_STATUS("FAN: ON",
                    "FAN ACTIVATED");
}

void FAN_OFF(void)
{
    IOCLR0 = FAN;

    fan_state = 0;

    LCD_SHOW_STATUS("FAN: OFF",
                    "FAN DEACTIVATED");
}

/* ---------------- NIGHT LAMP ---------------- */

void NIGHT_LAMP_ON(void)
{
    IOSET0 = NIGHT_LAMP;

    lamp_state = 1;

    LCD_SHOW_STATUS("NIGHT LAMP: ON",
                    "LAMP ACTIVATED");
}

void NIGHT_LAMP_OFF(void)
{
    IOCLR0 = NIGHT_LAMP;

    lamp_state = 0;

    LCD_SHOW_STATUS("NIGHT LAMP: OFF",
                    "LAMP DEACTIVATED");
}

/* ---------------- NURSE CALL BUZZER ---------------- */

void NURSE_CALL_ON(void)
{
    IOSET0 = BUZZER;

    buzzer_state = 1;

    LCD_SHOW_STATUS("NURSE CALL: ON",
                    "CALL ACTIVE");
}

void NURSE_CALL_OFF(void)
{
    IOCLR0 = BUZZER;

    buzzer_state = 0;

    LCD_SHOW_STATUS("NURSE CALL: OFF",
                    "CALL CLEARED");
}

/* ---------------- PATIENT CALL ---------------- */

void PATIENT_CALL(void)
{
    call_pending = 1;

    NURSE_CALL_ON();

    LCD_SHOW_STATUS("PATIENT CALL",
                    "REQUEST SENT");

    CLOUD_WRITE("callbutton", "1");
}

/* ---------------- NURSE ACKNOWLEDGEMENT ---------------- */

void CALL_ACKNOWLEDGED(void)
{
    call_pending = 0;

    NURSE_CALL_OFF();

    LCD_SHOW_STATUS("NURSE RESPONSE",
                    "CALL ACKNOWLEDGED");

    CLOUD_WRITE("callbutton", "0");
}

/* ---------------- BUTTON DETECTION ---------------- */

void BUTTON_CHECK(void)
{
    unsigned char button;

    button = (IOPIN0 & CALL_BUTTON) ? 1 : 0;

    if(old_button == 1 && button == 0)
    {
        delay_millisecond(50);

        if((IOPIN0 & CALL_BUTTON) == 0)
        {
            if(call_pending == 0)
            {
                PATIENT_CALL();
            }
        }
    }

    old_button = button;
}

/* ---------------- CLOUD CONTROL ---------------- */

void CLOUD_CONTROL(void)
{
    unsigned char value;

    /* BED LIGHT CONTROL */

    value = CLOUD_READ("relay1");

    if(value != bed_state)
    {
        if(value == 1)
            BED_LIGHT_ON();
        else
            BED_LIGHT_OFF();
    }

    /* FAN CONTROL */

    value = CLOUD_READ("relay2");

    if(value != fan_state)
    {
        if(value == 1)
            FAN_ON();
        else
            FAN_OFF();
    }

    /* NIGHT LAMP CONTROL */

    value = CLOUD_READ("relay3");

    if(value != lamp_state)
    {
        if(value == 1)
            NIGHT_LAMP_ON();
        else
            NIGHT_LAMP_OFF();
    }

    /* BUZZER CONTROL */

    value = CLOUD_READ("relay4");

    if(value != buzzer_state)
    {
        if(value == 1)
            NURSE_CALL_ON();
        else
            NURSE_CALL_OFF();
    }

    /* NURSE ACKNOWLEDGEMENT */

    if(call_pending == 1)
    {
        value = CLOUD_READ("callack");

        if(value == 1)
        {
            CALL_ACKNOWLEDGED();
        }
    }
}

/* ---------------- MAIN FUNCTION ---------------- */

int main(void)
{
    /* Initialize LCD first */

    LCD_INIT();

    /* Configure relay outputs */

    IODIR0 |= BED_LIGHT |
              FAN |
              NIGHT_LAMP |
              BUZZER;

    /* Configure patient button as input */

    IODIR0 &= ~CALL_BUTTON;

    /* Initially turn off all relays */

    IOCLR0 = BED_LIGHT |
             FAN |
             NIGHT_LAMP |
             BUZZER;

    /* Initialize UART */

    UART0_INIT();

    /* Display scrolling title */

    LCD_SCROLL_TITLE();

    LCD_SHOW_STATUS("CARELINK READY",
                    "SYSTEM STARTED");

    delay_millisecond(1000);

    /* Initialize ESP-01 */

    ESP_INIT();

    LCD_SHOW_STATUS("CARELINK ACTIVE",
                    "WAITING COMMAND");

    while(1)
    {
        /* Check patient call button */

        BUTTON_CHECK();

        /* Check cloud commands */

        CLOUD_CONTROL();

        delay_millisecond(500);
    }
}

