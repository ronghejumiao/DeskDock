/****************************************************************************
** Meta object code from reading C++ file 'framelesshelpercore_global.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../../../../third_party/framelesshelper/include/FramelessHelper/Core/framelesshelpercore_global.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'framelesshelpercore_global.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.10.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN11wangwenx19015FramelessHelper6GlobalE_t {};
} // unnamed namespace

template <> constexpr inline auto wangwenx190::FramelessHelper::Global::qt_create_metaobjectdata<qt_meta_tag_ZN11wangwenx19015FramelessHelper6GlobalE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "wangwenx190::FramelessHelper::Global",
        "Option",
        "UseCrossPlatformQtImplementation",
        "ForceHideWindowFrameBorder",
        "ForceShowWindowFrameBorder",
        "DisableWindowsSnapLayout",
        "WindowUseRoundCorners",
        "CenterWindowBeforeShow",
        "EnableBlurBehindWindow",
        "ForceNonNativeBackgroundBlur",
        "DisableLazyInitializationForMicaMaterial",
        "ForceNativeBackgroundBlur",
        "WindowUseSquareCorners",
        "Last",
        "SystemTheme",
        "Unknown",
        "Light",
        "Dark",
        "HighContrast",
        "SystemButtonType",
        "WindowIcon",
        "Help",
        "Minimize",
        "Maximize",
        "Restore",
        "Close",
        "DwmColorizationArea",
        "None",
        "StartMenu_TaskBar_ActionCenter",
        "TitleBar_WindowBorder",
        "All",
        "ButtonState",
        "Normal",
        "Hovered",
        "Pressed",
        "Released",
        "WindowsVersion",
        "_2000",
        "_XP",
        "_XP_64",
        "_Vista",
        "_Vista_SP1",
        "_Vista_SP2",
        "_7",
        "_7_SP1",
        "_8",
        "_8_1",
        "_8_1_Update1",
        "_10_1507",
        "_10_1511",
        "_10_1607",
        "_10_1703",
        "_10_1709",
        "_10_1803",
        "_10_1809",
        "_10_1903",
        "_10_1909",
        "_10_2004",
        "_10_20H2",
        "_10_21H1",
        "_10_21H2",
        "_10_22H2",
        "_11_21H2",
        "_11_22H2",
        "_WS_03",
        "_10",
        "_11",
        "Latest",
        "BlurMode",
        "Disable",
        "Default",
        "Windows_Aero",
        "Windows_Acrylic",
        "Windows_Mica",
        "Windows_MicaAlt",
        "WallpaperAspectStyle",
        "Fill",
        "Fit",
        "Stretch",
        "Tile",
        "Center",
        "Span",
        "RegistryRootKey",
        "ClassesRoot",
        "CurrentUser",
        "LocalMachine",
        "Users",
        "PerformanceData",
        "CurrentConfig",
        "DynData",
        "CurrentUserLocalSettings",
        "PerformanceText",
        "PerformanceNlsText",
        "WindowEdge",
        "Left",
        "Top",
        "Right",
        "Bottom",
        "WindowEdges",
        "DpiAwareness",
        "Unaware",
        "System",
        "PerMonitor",
        "PerMonitorVersion2",
        "Unaware_GdiScaled",
        "WindowCornerStyle",
        "Square",
        "Round"
    };

    QtMocHelpers::UintData qt_methods {
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
        // enum 'Option'
        QtMocHelpers::EnumData<Option>(1, 1, QMC::EnumIsScoped).add({
            {    2, Option::UseCrossPlatformQtImplementation },
            {    3, Option::ForceHideWindowFrameBorder },
            {    4, Option::ForceShowWindowFrameBorder },
            {    5, Option::DisableWindowsSnapLayout },
            {    6, Option::WindowUseRoundCorners },
            {    7, Option::CenterWindowBeforeShow },
            {    8, Option::EnableBlurBehindWindow },
            {    9, Option::ForceNonNativeBackgroundBlur },
            {   10, Option::DisableLazyInitializationForMicaMaterial },
            {   11, Option::ForceNativeBackgroundBlur },
            {   12, Option::WindowUseSquareCorners },
            {   13, Option::Last },
        }),
        // enum 'SystemTheme'
        QtMocHelpers::EnumData<SystemTheme>(14, 14, QMC::EnumIsScoped).add({
            {   15, SystemTheme::Unknown },
            {   16, SystemTheme::Light },
            {   17, SystemTheme::Dark },
            {   18, SystemTheme::HighContrast },
        }),
        // enum 'SystemButtonType'
        QtMocHelpers::EnumData<SystemButtonType>(19, 19, QMC::EnumIsScoped).add({
            {   15, SystemButtonType::Unknown },
            {   20, SystemButtonType::WindowIcon },
            {   21, SystemButtonType::Help },
            {   22, SystemButtonType::Minimize },
            {   23, SystemButtonType::Maximize },
            {   24, SystemButtonType::Restore },
            {   25, SystemButtonType::Close },
            {   13, SystemButtonType::Last },
        }),
        // enum 'DwmColorizationArea'
        QtMocHelpers::EnumData<DwmColorizationArea>(26, 26, QMC::EnumIsScoped).add({
            {   27, DwmColorizationArea::None },
            {   28, DwmColorizationArea::StartMenu_TaskBar_ActionCenter },
            {   29, DwmColorizationArea::TitleBar_WindowBorder },
            {   30, DwmColorizationArea::All },
        }),
        // enum 'ButtonState'
        QtMocHelpers::EnumData<ButtonState>(31, 31, QMC::EnumIsScoped).add({
            {   32, ButtonState::Normal },
            {   33, ButtonState::Hovered },
            {   34, ButtonState::Pressed },
            {   35, ButtonState::Released },
        }),
        // enum 'WindowsVersion'
        QtMocHelpers::EnumData<WindowsVersion>(36, 36, QMC::EnumIsScoped).add({
            {   37, WindowsVersion::_2000 },
            {   38, WindowsVersion::_XP },
            {   39, WindowsVersion::_XP_64 },
            {   40, WindowsVersion::_Vista },
            {   41, WindowsVersion::_Vista_SP1 },
            {   42, WindowsVersion::_Vista_SP2 },
            {   43, WindowsVersion::_7 },
            {   44, WindowsVersion::_7_SP1 },
            {   45, WindowsVersion::_8 },
            {   46, WindowsVersion::_8_1 },
            {   47, WindowsVersion::_8_1_Update1 },
            {   48, WindowsVersion::_10_1507 },
            {   49, WindowsVersion::_10_1511 },
            {   50, WindowsVersion::_10_1607 },
            {   51, WindowsVersion::_10_1703 },
            {   52, WindowsVersion::_10_1709 },
            {   53, WindowsVersion::_10_1803 },
            {   54, WindowsVersion::_10_1809 },
            {   55, WindowsVersion::_10_1903 },
            {   56, WindowsVersion::_10_1909 },
            {   57, WindowsVersion::_10_2004 },
            {   58, WindowsVersion::_10_20H2 },
            {   59, WindowsVersion::_10_21H1 },
            {   60, WindowsVersion::_10_21H2 },
            {   61, WindowsVersion::_10_22H2 },
            {   62, WindowsVersion::_11_21H2 },
            {   63, WindowsVersion::_11_22H2 },
            {   64, WindowsVersion::_WS_03 },
            {   65, WindowsVersion::_10 },
            {   66, WindowsVersion::_11 },
            {   67, WindowsVersion::Latest },
        }),
        // enum 'BlurMode'
        QtMocHelpers::EnumData<BlurMode>(68, 68, QMC::EnumIsScoped).add({
            {   69, BlurMode::Disable },
            {   70, BlurMode::Default },
            {   71, BlurMode::Windows_Aero },
            {   72, BlurMode::Windows_Acrylic },
            {   73, BlurMode::Windows_Mica },
            {   74, BlurMode::Windows_MicaAlt },
        }),
        // enum 'WallpaperAspectStyle'
        QtMocHelpers::EnumData<WallpaperAspectStyle>(75, 75, QMC::EnumIsScoped).add({
            {   76, WallpaperAspectStyle::Fill },
            {   77, WallpaperAspectStyle::Fit },
            {   78, WallpaperAspectStyle::Stretch },
            {   79, WallpaperAspectStyle::Tile },
            {   80, WallpaperAspectStyle::Center },
            {   81, WallpaperAspectStyle::Span },
        }),
        // enum 'RegistryRootKey'
        QtMocHelpers::EnumData<RegistryRootKey>(82, 82, QMC::EnumIsScoped).add({
            {   83, RegistryRootKey::ClassesRoot },
            {   84, RegistryRootKey::CurrentUser },
            {   85, RegistryRootKey::LocalMachine },
            {   86, RegistryRootKey::Users },
            {   87, RegistryRootKey::PerformanceData },
            {   88, RegistryRootKey::CurrentConfig },
            {   89, RegistryRootKey::DynData },
            {   90, RegistryRootKey::CurrentUserLocalSettings },
            {   91, RegistryRootKey::PerformanceText },
            {   92, RegistryRootKey::PerformanceNlsText },
        }),
        // enum 'WindowEdge'
        QtMocHelpers::EnumData<WindowEdge>(93, 93, QMC::EnumIsScoped).add({
            {   94, WindowEdge::Left },
            {   95, WindowEdge::Top },
            {   96, WindowEdge::Right },
            {   97, WindowEdge::Bottom },
        }),
        // flag 'WindowEdges'
        QtMocHelpers::EnumData<WindowEdges>(98, 93, QMC::EnumIsFlag | QMC::EnumIsScoped).add({
            {   94, WindowEdge::Left },
            {   95, WindowEdge::Top },
            {   96, WindowEdge::Right },
            {   97, WindowEdge::Bottom },
        }),
        // enum 'DpiAwareness'
        QtMocHelpers::EnumData<DpiAwareness>(99, 99, QMC::EnumIsScoped).add({
            {   15, DpiAwareness::Unknown },
            {  100, DpiAwareness::Unaware },
            {  101, DpiAwareness::System },
            {  102, DpiAwareness::PerMonitor },
            {  103, DpiAwareness::PerMonitorVersion2 },
            {  104, DpiAwareness::Unaware_GdiScaled },
        }),
        // enum 'WindowCornerStyle'
        QtMocHelpers::EnumData<WindowCornerStyle>(105, 105, QMC::EnumIsScoped).add({
            {   70, WindowCornerStyle::Default },
            {  106, WindowCornerStyle::Square },
            {  107, WindowCornerStyle::Round },
        }),
    };
    return QtMocHelpers::metaObjectData<void, qt_meta_tag_ZN11wangwenx19015FramelessHelper6GlobalE_t>(QMC::PropertyAccessInStaticMetaCall, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}

static constexpr auto qt_staticMetaObjectContent_ZN11wangwenx19015FramelessHelper6GlobalE =
    wangwenx190::FramelessHelper::Global::qt_create_metaobjectdata<qt_meta_tag_ZN11wangwenx19015FramelessHelper6GlobalE_t>();
static constexpr auto qt_staticMetaObjectStaticContent_ZN11wangwenx19015FramelessHelper6GlobalE =
    qt_staticMetaObjectContent_ZN11wangwenx19015FramelessHelper6GlobalE.staticData;
static constexpr auto qt_staticMetaObjectRelocatingContent_ZN11wangwenx19015FramelessHelper6GlobalE =
    qt_staticMetaObjectContent_ZN11wangwenx19015FramelessHelper6GlobalE.relocatingData;

Q_CONSTINIT const QMetaObject wangwenx190::FramelessHelper::Global::staticMetaObject = { {
    nullptr,
    qt_staticMetaObjectStaticContent_ZN11wangwenx19015FramelessHelper6GlobalE.stringdata,
    qt_staticMetaObjectStaticContent_ZN11wangwenx19015FramelessHelper6GlobalE.data,
    nullptr,
    nullptr,
    qt_staticMetaObjectRelocatingContent_ZN11wangwenx19015FramelessHelper6GlobalE.metaTypes,
    nullptr
} };

QT_WARNING_POP
