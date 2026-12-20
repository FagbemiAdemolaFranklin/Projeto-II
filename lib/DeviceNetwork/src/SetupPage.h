#pragma once

#include <Arduino.h>

static const char SETUP_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Wi-Fi setup</title>
  <style>
    :root { color-scheme: light dark; --page: #f2f2f2; --card: #fff; --text: #111; }
    @media (prefers-color-scheme: dark) {
      :root { --page: #121212; --card: #1e1e1e; --text: #fff; }
    }
    body { margin: 0; min-height: 100vh; display: grid; place-items: center;
           font-family: Arial, sans-serif; background: var(--page); color: var(--text); }
    form { width: 280px; padding: 28px; border-radius: 10px; background: var(--card);
           display: grid; gap: 14px; }
    h1 { margin: 0; font-size: 1.3rem; text-align: center; }
    input, button { width: 100%; box-sizing: border-box; padding: 10px; font-size: 1rem;
                    border-radius: 5px; border: 1px solid #888; }
    button { border: 0; background: #0069d9; color: #fff; cursor: pointer; }
  </style>
</head>
<body>
  <form action="/wifi" method="post">
    <h1>Wi-Fi setup</h1>
    <label>Network name<input name="ssid" maxlength="32" required></label>
    <label>Password<input name="password" type="password" maxlength="63"></label>
    <button>Save and restart</button>
  </form>
</body>
</html>
)rawliteral";
