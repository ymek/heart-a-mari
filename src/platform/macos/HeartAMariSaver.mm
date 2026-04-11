#import "HeartAMariSaver.h"

#import <AppKit/AppKit.h>

#include <chrono>
#include <cmath>
#include <memory>
#include <string>

#include "heart_a_mari/config.hpp"
#include "heart_a_mari/engine.hpp"

using heart_a_mari::Color;
using heart_a_mari::ColorMode;
using heart_a_mari::HeartAMariEngine;
using heart_a_mari::HeartConfig;
using heart_a_mari::MotionMode;

static NSString* const kModuleName = @"com.heartamari.saver";
static NSString* const kConfigKey = @"config_text";

namespace {

NSString* ToNSString(const std::string& value) {
    return [NSString stringWithUTF8String:value.c_str()];
}

std::string ToStdString(NSString* value) {
    return value ? std::string(value.UTF8String) : std::string {};
}

NSColor* ToNSColor(Color color) {
    return [NSColor colorWithCalibratedRed:color.r green:color.g blue:color.b alpha:color.a];
}

Color FromNSColor(NSColor* color) {
    NSColor* srgb = [color colorUsingColorSpace:[NSColorSpace sRGBColorSpace]];
    return {
        static_cast<float>(srgb.redComponent),
        static_cast<float>(srgb.greenComponent),
        static_cast<float>(srgb.blueComponent),
        1.0f,
    };
}

NSInteger IndexForColorMode(ColorMode mode) {
    switch (mode) {
        case ColorMode::Rainbow:
            return 0;
        case ColorMode::BlackWhite:
            return 1;
        case ColorMode::Solid:
            return 2;
    }
    return 0;
}

ColorMode ColorModeForIndex(NSInteger index) {
    switch (index) {
        case 1:
            return ColorMode::BlackWhite;
        case 2:
            return ColorMode::Solid;
        default:
            return ColorMode::Rainbow;
    }
}

NSInteger IndexForMotionMode(MotionMode mode) {
    switch (mode) {
        case MotionMode::Rain:
            return 0;
        case MotionMode::Fade:
            return 1;
    }
    return 0;
}

MotionMode MotionModeForIndex(NSInteger index) {
    return index == 1 ? MotionMode::Fade : MotionMode::Rain;
}

HeartConfig LoadConfig() {
    ScreenSaverDefaults* defaults = [ScreenSaverDefaults defaultsForModuleWithName:kModuleName];
    const std::string defaultText = heart_a_mari::serialize_config(HeartConfig {});
    [defaults registerDefaults:@{kConfigKey : ToNSString(defaultText)}];
    NSString* text = [defaults stringForKey:kConfigKey];
    return heart_a_mari::merge_config_text(HeartConfig {}, ToStdString(text));
}

void SaveConfig(const HeartConfig& config) {
    ScreenSaverDefaults* defaults = [ScreenSaverDefaults defaultsForModuleWithName:kModuleName];
    [defaults setObject:ToNSString(heart_a_mari::serialize_config(config)) forKey:kConfigKey];
    [defaults synchronize];
}

}  // namespace

@interface HeartAMariCanvasView : NSView
@property(nonatomic, assign) HeartAMariEngine* engine;
@property(nonatomic, assign) NSTimeInterval elapsedTime;
@end

@implementation HeartAMariCanvasView

- (void)setFrameSize:(NSSize)newSize {
    [super setFrameSize:newSize];
    if (self.engine != nullptr) {
        self.engine->resize(static_cast<int>(newSize.width), static_cast<int>(newSize.height));
    }
}

- (void)drawRect:(NSRect)dirtyRect {
    (void)dirtyRect;
    if (self.engine == nullptr) {
        return;
    }

    const auto& config = self.engine->config();
    const auto& particles = self.engine->particles();
    CGContextRef context = [[NSGraphicsContext currentContext] CGContext];
    if (context == nullptr) {
        return;
    }

    const NSRect bounds = self.bounds;
    CGContextSetRGBFillColor(context, config.background_color.r, config.background_color.g, config.background_color.b, config.background_color.a);
    CGContextFillRect(context, CGRectMake(0, 0, bounds.size.width, bounds.size.height));

    CGContextSetLineWidth(context, 1.0);
    if (config.motion_mode == MotionMode::Rain) {
        CGContextSetRGBStrokeColor(context, 1.0, 1.0, 1.0, 0.03);
        for (int x = 0; x < static_cast<int>(bounds.size.width); x += 64) {
            CGContextMoveToPoint(context, x, bounds.size.height);
            CGContextAddLineToPoint(context, x + 16, 0);
        }
        CGContextStrokePath(context);
    }

    auto heart_x = [](float t) -> float {
        return 16.0f * std::pow(std::sin(t), 3.0f) / 18.0f;
    };
    auto heart_y = [](float t) -> float {
        return (13.0f * std::cos(t) - 5.0f * std::cos(2.0f * t) - 2.0f * std::cos(3.0f * t) - std::cos(4.0f * t)) / 18.0f;
    };

    const float pulse_scale = 1.0f + 0.06f * std::sin(self.elapsedTime * 2.0f);
    for (const auto& particle : particles) {
        const float local_pulse = pulse_scale + 0.03f * std::sin(self.elapsedTime + particle.pulse);
        const float scale = particle.size * local_pulse;
        const float radians = particle.rotation_degrees * 3.14159265359f / 180.0f;
        const float cos_r = std::cos(radians);
        const float sin_r = std::sin(radians);

        auto point_for_t = [&](float t, float* out_x, float* out_y) {
            const float lx = heart_x(t) * scale;
            const float ly = heart_y(t) * scale;
            *out_x = particle.position.x + ((lx * cos_r) - (ly * sin_r));
            *out_y = particle.position.y + ((lx * sin_r) + (ly * cos_r));
        };

        CGContextSetRGBFillColor(context, particle.color.r, particle.color.g, particle.color.b, particle.color.a);
        bool is_first = true;
        for (int step = 0; step <= 96; ++step) {
            const float t = (static_cast<float>(step) / 96.0f) * 2.0f * 3.14159265359f;
            float px = 0.0f;
            float py = 0.0f;
            point_for_t(t, &px, &py);
            if (is_first) {
                CGContextMoveToPoint(context, px, py);
                is_first = false;
            } else {
                CGContextAddLineToPoint(context, px, py);
            }
        }
        CGContextClosePath(context);
        CGContextFillPath(context);

        CGContextSetRGBStrokeColor(context, 1.0, 1.0, 1.0, particle.color.a * 0.14f);
        is_first = true;
        for (int step = 0; step <= 96; ++step) {
            const float t = (static_cast<float>(step) / 96.0f) * 2.0f * 3.14159265359f;
            float px = 0.0f;
            float py = 0.0f;
            point_for_t(t, &px, &py);
            if (is_first) {
                CGContextMoveToPoint(context, px, py);
                is_first = false;
            } else {
                CGContextAddLineToPoint(context, px, py);
            }
        }
        CGContextClosePath(context);
        CGContextStrokePath(context);
    }
}

@end

@interface HeartAMariSaver ()
@property(nonatomic, strong) HeartAMariCanvasView* glView;
@property(nonatomic, strong) NSWindow* configurationSheet;
@property(nonatomic, strong) NSPopUpButton* colorModePopup;
@property(nonatomic, strong) NSPopUpButton* motionModePopup;
@property(nonatomic, strong) NSColorWell* solidColorWell;
@property(nonatomic, strong) NSButton* rotateHeartsCheckbox;
@property(nonatomic, strong) NSColorWell* backgroundColorWell;
@property(nonatomic, strong) NSTextField* maxHeartsField;
@end

@implementation HeartAMariSaver {
    std::unique_ptr<HeartAMariEngine> _engine;
    std::chrono::steady_clock::time_point _lastFrameTime;
    NSTimeInterval _elapsedTime;
}

- (instancetype)initWithFrame:(NSRect)frame isPreview:(BOOL)isPreview {
    self = [super initWithFrame:frame isPreview:isPreview];
    if (self != nil) {
        [self setAnimationTimeInterval:1.0 / 30.0];
        _engine = std::make_unique<HeartAMariEngine>();
        _engine->set_config(LoadConfig());

        _glView = [[HeartAMariCanvasView alloc] initWithFrame:self.bounds];
        _glView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        _glView.engine = _engine.get();
        _engine->resize(static_cast<int>(self.bounds.size.width), static_cast<int>(self.bounds.size.height));
        [self addSubview:_glView];
        _lastFrameTime = std::chrono::steady_clock::now();
    }
    return self;
}

- (void)startAnimation {
    [super startAnimation];
    _lastFrameTime = std::chrono::steady_clock::now();
}

- (void)animateOneFrame {
    const auto now = std::chrono::steady_clock::now();
    const std::chrono::duration<float> delta = now - _lastFrameTime;
    _lastFrameTime = now;
    _elapsedTime += delta.count();
    _engine->update(delta.count());
    self.glView.elapsedTime = _elapsedTime;
    [self.glView setNeedsDisplay:YES];
}

- (BOOL)hasConfigureSheet {
    return YES;
}

- (void)populateSheetControls {
    HeartConfig config = _engine->config();
    [self.colorModePopup selectItemAtIndex:IndexForColorMode(config.color_mode)];
    [self.motionModePopup selectItemAtIndex:IndexForMotionMode(config.motion_mode)];
    [self.solidColorWell setColor:ToNSColor(config.solid_color)];
    [self.rotateHeartsCheckbox setState:config.rotate_hearts ? NSControlStateValueOn : NSControlStateValueOff];
    [self.backgroundColorWell setColor:ToNSColor(config.background_color)];
    self.maxHeartsField.stringValue = [NSString stringWithFormat:@"%d", config.max_hearts];
    self.maxHeartsField.placeholderString = [NSString stringWithFormat:@"%d", HeartConfig {}.max_hearts];
}

- (NSWindow*)buildConfigurationSheet {
    NSWindow* sheet = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 360, 280)
                                                  styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable)
                                                    backing:NSBackingStoreBuffered
                                                      defer:NO];
    [sheet setReleasedWhenClosed:NO];
    NSView* content = sheet.contentView;

    auto addLabel = ^NSTextField*(NSString* title, NSRect frame) {
        NSTextField* label = [[NSTextField alloc] initWithFrame:frame];
        label.editable = NO;
        label.bezeled = NO;
        label.drawsBackground = NO;
        label.stringValue = title;
        label.selectable = NO;
        [content addSubview:label];
        return label;
    };

    addLabel(@"Color mode", NSMakeRect(20, 226, 100, 20));
    self.colorModePopup = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(150, 222, 180, 26) pullsDown:NO];
    [self.colorModePopup addItemsWithTitles:@[@"Rainbow", @"Black & White", @"Solid Color"]];
    [content addSubview:self.colorModePopup];

    addLabel(@"Direction", NSMakeRect(20, 188, 100, 20));
    self.motionModePopup = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(150, 184, 180, 26) pullsDown:NO];
    [self.motionModePopup addItemsWithTitles:@[@"Rain", @"Fade"]];
    [content addSubview:self.motionModePopup];

    addLabel(@"Solid color", NSMakeRect(20, 150, 100, 20));
    self.solidColorWell = [[NSColorWell alloc] initWithFrame:NSMakeRect(150, 146, 60, 28)];
    [content addSubview:self.solidColorWell];

    self.rotateHeartsCheckbox = [[NSButton alloc] initWithFrame:NSMakeRect(20, 112, 220, 22)];
    [self.rotateHeartsCheckbox setButtonType:NSButtonTypeSwitch];
    self.rotateHeartsCheckbox.title = @"Rotate hearts";
    [content addSubview:self.rotateHeartsCheckbox];

    addLabel(@"Background", NSMakeRect(20, 76, 100, 20));
    self.backgroundColorWell = [[NSColorWell alloc] initWithFrame:NSMakeRect(150, 72, 60, 28)];
    [content addSubview:self.backgroundColorWell];

    addLabel(@"Max hearts", NSMakeRect(20, 40, 100, 20));
    self.maxHeartsField = [[NSTextField alloc] initWithFrame:NSMakeRect(150, 36, 80, 24)];
    [content addSubview:self.maxHeartsField];

    NSButton* cancelButton = [[NSButton alloc] initWithFrame:NSMakeRect(188, 8, 70, 28)];
    cancelButton.title = @"Cancel";
    cancelButton.target = self;
    cancelButton.action = @selector(cancelConfiguration:);
    [content addSubview:cancelButton];

    NSButton* saveButton = [[NSButton alloc] initWithFrame:NSMakeRect(270, 8, 70, 28)];
    saveButton.title = @"Save";
    saveButton.keyEquivalent = @"\r";
    saveButton.bezelStyle = NSBezelStyleRounded;
    saveButton.target = self;
    saveButton.action = @selector(saveConfiguration:);
    [content addSubview:saveButton];

    return sheet;
}

- (NSWindow*)configureSheet {
    if (self.configurationSheet == nil) {
        self.configurationSheet = [self buildConfigurationSheet];
    }
    [self populateSheetControls];
    return self.configurationSheet;
}

- (IBAction)cancelConfiguration:(id)sender {
    (void)sender;
    [[NSApplication sharedApplication] endSheet:self.configurationSheet];
    [self.configurationSheet orderOut:nil];
}

- (IBAction)saveConfiguration:(id)sender {
    (void)sender;
    HeartConfig config = _engine->config();
    config.color_mode = ColorModeForIndex(self.colorModePopup.indexOfSelectedItem);
    config.motion_mode = MotionModeForIndex(self.motionModePopup.indexOfSelectedItem);
    config.solid_color = FromNSColor(self.solidColorWell.color);
    config.rotate_hearts = self.rotateHeartsCheckbox.state == NSControlStateValueOn;
    config.background_color = FromNSColor(self.backgroundColorWell.color);
    const NSInteger maxHeartsValue = self.maxHeartsField.integerValue;
    config.max_hearts = maxHeartsValue > 0 ? static_cast<int>(maxHeartsValue) : HeartConfig {}.max_hearts;
    _engine->set_config(config);
    SaveConfig(config);
    [[NSApplication sharedApplication] endSheet:self.configurationSheet];
    [self.configurationSheet orderOut:nil];
}

@end
