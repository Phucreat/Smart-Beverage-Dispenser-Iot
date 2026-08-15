# Contributing to Smart Drink Dispenser IoT

Thank you for your interest in contributing to this open-source project!

## How to Contribute

1. **Fork the Repository**
2. **Create a Feature Branch** (`git checkout -b feature/AmazingFeature`)
3. **Commit your Changes** (`git commit -m 'Add some AmazingFeature'`)
4. **Push to the Branch** (`git push origin feature/AmazingFeature`)
5. **Open a Pull Request**

## Code Style & Standards

- Embedded C++: Follow standard Arduino / ESP-IDF naming conventions.
- Hardware Safety: Always ensure motor safety interlocks and timeouts are maintained.
- Credentials: Never commit private WiFi or MQTT credentials (keep `config.h` gitignored).
