# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview
This is a pharmaceutical quality control system (PharmQCS) built with C++ and Qt framework. It's a Windows desktop application designed for industrial use in pharmaceutical manufacturing environments with a full-screen interface and touch-based interaction.

## Build System and Development Environment
- **IDE**: Visual Studio with Qt integration
- **Framework**: Qt 6.10.1 (MSVC 2022 64-bit)
- **Language**: C++17 or later
- **Build Configuration**: Uses MSBuild with Visual Studio project files (.vcxproj)
- **Modules**: core, gui, widgets, sql, printsupport, serialbus, pdf
- **Platform**: Windows x64 only

### Build Commands
```bash
# The project uses Visual Studio solution files
# Open PharmQCS.sln in Visual Studio and build
# Or use MSBuild directly:
msbuild PharmQCS.sln /p:Configuration=Debug /p:Platform=x64
msbuild PharmQCS.sln /p:Configuration=Release /p:Platform=x64
```

## Code Architecture and Structure

### Main Application Flow
1. **Entry Point**: `main.cpp` - Handles license verification, database initialization, and user authentication
2. **Main Window**: `Views/PharmQCS.h/cpp` - Central hub managing all pages and navigation
3. **Authentication**: License verification → User login → Main application
4. **UI Pattern**: Full-screen application with stacked widget navigation

### Core Components

#### 1. Main Window System (`Views/PharmQCS.*`)
- Central `QMainWindow` managing all application pages
- Dynamic header navigation with context-sensitive buttons
- Status bar with user info, version, mode, and connection status
- Stacked widget for page management
- Time update system with QTimer

#### 2. Database Management (`Models/DatabaseManager.*`)
- SQLite-based user and permission management
- Password hashing with QCryptographicHash
- User authentication and role-based access control
- Login attempt tracking and account lockout mechanisms

#### 3. Authentication Flow
- License verification system (`Views/LicenseDialog.*`)
- User login with role-based access (`Views/LoginDialog.*`)
- Device lock mechanism (`Models/DeviceLock.*`)

#### 4. Page System
Each major feature is implemented as a separate page widget under `Views/`:
- **MainPage** - Dashboard/home screen
- **RecipePage** - Recipe creation and editing
- **RecipeListPage** - Recipe management and selection
- **PrintPage** - Printing functionality
- **ReportPage** - Reporting features
- **SettingsPage** - Application configuration
- **UserPage** - User management
- **ServicePage** - Maintenance functions

#### 5. Hardware Integration
- Modbus TCP client for industrial communication (`Models/ModbusTcpClient.*`)
- Hardware address mapping system (`HardwareAddressMapping.*`)
- Virtual keyboard for touch input (`Views/VirtualKeyboard.*`)

#### 6. Special Features
- PDF viewing and printing (`Views/PdfMultiPagView.*`)
- Collapsible UI components (`Views/CollapsibleBox.*`)
- Recipe serialization to JSON with encryption support

## Key Development Patterns

### UI Navigation
- Uses `QStackedWidget` for page management
- Dynamic header updates based on current context
- Custom button styling with Qt Style Sheets
- Touch-friendly interface with large buttons and virtual keyboard

### Data Management
- JSON serialization for recipe data
- SQLite for user/permission data
- File-based storage for recipes with optional encryption
- MVC pattern in some components

### Error Handling
- Graceful degradation for hardware connectivity
- User-friendly error messages
- Logging through qDebug() statements

## Common Development Tasks

### Adding a New Page
1. Create new header/implementation files under `Views/` inheriting from QWidget
2. Add forward declaration in `Views/PharmQCS.h`
3. Add page creation in `PharmQCS::initContentPages()`
4. Add module data in `PharmQCS::initData()`
5. Update navigation logic as needed

### Adding New Recipe Fields
1. Add UI controls in `RecipePage.cpp`
2. Update `toJsonObject()` and constructor to handle new fields
3. Update UI creation functions as needed

### Database Schema Changes
1. Modify schema in `database_schema.sql`
2. Update `DatabaseManager` methods to handle new schema
3. Update relevant UI components to use new fields

## Testing and Debugging
- Use qDebug() statements for logging
- Test with virtual keyboard enabled for touch interaction
- Verify database operations with SQLite tools
- Test recipe loading/saving with various data scenarios

## Important Notes
- Application runs full-screen with custom window decorations
- Virtual keyboard automatically appears for input fields
- Recipe files can be encrypted (implementation exists but may need refinement)
- Hardware status monitoring integrated in status bar
- Multi-language support through Qt translation system (if implemented)