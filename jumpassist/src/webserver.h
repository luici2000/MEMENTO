#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <Arduino.h>

bool webserver_init();
void webserver_start();
void webserver_stop();
String webserver_get_ip();
bool webserver_is_client_connected();

#endif
