# {{PROJECT_NAME}}

{{PROJECT_DESCRIPTION}}

## Building

To build this OAOS native application:

```bash
mkdir build && cd build
cmake ..
make
```

Or use the OAOS build tool:

```bash
oaos-build --config debug
```

## Running

### On Emulator

1. Start the OAOS emulator:
   ```bash
   oaos-emulator start <emulator-name>
   ```

2. Install and run the application:
   ```bash
   oaos-install ./build/{{PROJECT_NAME}}
   ```

### On Device

1. Connect your OAOS device via ADB
2. Install the application:
   ```bash
   adb install ./build/{{PROJECT_NAME}}.apk
   ```

## Debugging

To debug the application:

```bash
oaos-debug --device emulator ./build/{{PROJECT_NAME}}
```

## Project Structure

- `src/main.cpp` - Application entry point
- `src/application.h/cpp` - Main application class
- `CMakeLists.txt` - Build configuration
- `README.md` - This file

## Dependencies

This project uses the following OAOS frameworks:

- **Native API** - Core system integration
- **UI Framework** - User interface components

## License

{{PROJECT_LICENSE}}

## Author

{{PROJECT_AUTHOR}}