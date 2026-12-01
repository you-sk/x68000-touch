/* Included by the iOS host after x68000LoadedCore(). */
@interface X68Devices : UIView <UIDocumentPickerDelegate>
@end

@implementation X68Devices {
    UIButton *_drives[2];
    UIButton *_reset;
    UISegmentedControl *_controllerMode;
    UIView *_trackpad;
    UIButton *_mouseButtons[2];
    unsigned _mouseHeld;
    CGPoint _lastPan;
    UIButton *_pad[6];
    uint16_t _held;
    NSUInteger _selectedDrive;
    NSTimer *_refresh;
}

- (instancetype)initWithFrame:(CGRect)frame
{
    if (!(self = [super initWithFrame:frame])) return nil;
    for (NSUInteger i = 0; i < 2; i++) {
        UIButton *drive = [UIButton buttonWithType:UIButtonTypeSystem];
        drive.tag = i;
        drive.contentHorizontalAlignment = UIControlContentHorizontalAlignmentLeft;
        drive.titleLabel.lineBreakMode = NSLineBreakByTruncatingMiddle;
        [drive addTarget:self action:@selector(selectImage:) forControlEvents:UIControlEventTouchUpInside];
        [self addSubview:drive];
        _drives[i] = drive;
    }
    _reset = [UIButton buttonWithType:UIButtonTypeSystem];
    [_reset setTitle:@"本体リセット" forState:UIControlStateNormal];
    _reset.accessibilityHint = @"現在のディスクをセットしたままX68000を再起動";
    [_reset addTarget:self action:@selector(resetMachine:) forControlEvents:UIControlEventTouchUpInside];
    [self addSubview:_reset];
    _controllerMode = [[UISegmentedControl alloc] initWithItems:@[@"ジョイスティック 1", @"マウス"]];
    _controllerMode.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    _controllerMode.selectedSegmentIndex = 0;
    [_controllerMode addTarget:self action:@selector(changeController) forControlEvents:UIControlEventValueChanged];
    [self addSubview:_controllerMode];
    RARCH_AUTORELEASE(_controllerMode);
    _trackpad = [[UIView alloc] initWithFrame:CGRectZero];
    _trackpad.backgroundColor = [UIColor colorWithWhite:0.16 alpha:1];
    _trackpad.layer.cornerRadius = 12;
    _trackpad.hidden = YES;
    _trackpad.isAccessibilityElement = YES;
    _trackpad.accessibilityLabel = @"トラックパッド";
    UIPanGestureRecognizer *pan = [[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(moveMouse:)];
    pan.maximumNumberOfTouches = 1;
    [_trackpad addGestureRecognizer:pan];
    RARCH_AUTORELEASE(pan);
    [self addSubview:_trackpad];
    RARCH_AUTORELEASE(_trackpad);
    for (unsigned i = 0; i < 2; i++) {
        UIButton *button = [UIButton buttonWithType:UIButtonTypeCustom];
        button.tag = 1u << i;
        [button setTitle:(i ? @"右クリック" : @"左クリック") forState:UIControlStateNormal];
        button.hidden = YES;
        button.layer.cornerRadius = 8;
        button.backgroundColor = [UIColor colorWithWhite:0.24 alpha:1];
        [button addTarget:self action:@selector(mouseDown:) forControlEvents:UIControlEventTouchDown];
        [button addTarget:self action:@selector(mouseUp:) forControlEvents:
            UIControlEventTouchUpInside | UIControlEventTouchUpOutside | UIControlEventTouchCancel];
        [self addSubview:button];
        _mouseButtons[i] = button;
    }
    NSArray *titles = @[@"↑", @"↓", @"←", @"→", @"A", @"B"];
    const unsigned ids[] = {RETRO_DEVICE_ID_JOYPAD_UP, RETRO_DEVICE_ID_JOYPAD_DOWN,
        RETRO_DEVICE_ID_JOYPAD_LEFT, RETRO_DEVICE_ID_JOYPAD_RIGHT,
        RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B};
    for (NSUInteger i = 0; i < 6; i++) {
        UIButton *key = [UIButton buttonWithType:UIButtonTypeCustom];
        key.tag = ids[i];
        [key setTitle:titles[i] forState:UIControlStateNormal];
        key.titleLabel.font = [UIFont systemFontOfSize:22 weight:UIFontWeightSemibold];
        key.backgroundColor = [UIColor colorWithWhite:0.22 alpha:1];
        key.layer.cornerRadius = i < 4 ? 9 : 24;
        [key addTarget:self action:@selector(pressPad:) forControlEvents:UIControlEventTouchDown | UIControlEventTouchDragEnter];
        [key addTarget:self action:@selector(releasePad:) forControlEvents:UIControlEventTouchCancel |
            UIControlEventTouchUpInside | UIControlEventTouchUpOutside | UIControlEventTouchDragExit];
        [self addSubview:key];
        _pad[i] = key;
    }
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(resetPad)
        name:UIApplicationWillResignActiveNotification object:nil];
    return self;
}

- (void)sendMouseX:(int)x y:(int)y reset:(BOOL)reset
{
    void *core = x68000LoadedCore();
    if (!core) return;
    void (*send)(int, int, unsigned, bool) = (void (*)(int, int, unsigned, bool))dlsym(core, "retro_px68k_trackpad");
    if (send) send(x, y, _mouseHeld, reset);
    dlclose(core);
}

- (void)moveMouse:(UIPanGestureRecognizer *)pan
{
    CGPoint position = [pan translationInView:_trackpad];
    if (pan.state == UIGestureRecognizerStateBegan) _lastPan = CGPointZero;
    if (pan.state == UIGestureRecognizerStateCancelled) return;
    int x = (int)lrint((position.x - _lastPan.x) * 1.5);
    int y = (int)lrint((position.y - _lastPan.y) * 1.5);
    _lastPan.x += x / 1.5;
    _lastPan.y += y / 1.5;
    if (x || y) [self sendMouseX:x y:y reset:NO];
}

- (void)mouseDown:(UIButton *)button
{
    _mouseHeld |= button.tag;
    button.backgroundColor = UIColor.systemBlueColor;
    [self sendMouseX:0 y:0 reset:NO];
}

- (void)mouseUp:(UIButton *)button
{
    _mouseHeld &= ~button.tag;
    button.backgroundColor = [UIColor colorWithWhite:0.24 alpha:1];
    [self sendMouseX:0 y:0 reset:NO];
}

- (void)changeController
{
    [self resetPad];
    BOOL mouse = _controllerMode.selectedSegmentIndex == 1;
    for (unsigned i = 0; i < 6; i++) _pad[i].hidden = mouse;
    for (unsigned i = 0; i < 2; i++) _mouseButtons[i].hidden = !mouse;
    _trackpad.hidden = !mouse;
}

- (void)sendPad
{
    void *core = x68000LoadedCore();
    if (!core) return;
    void (*send)(uint16_t) = (void (*)(uint16_t))dlsym(core, "retro_px68k_joypad");
    if (send) send(_held);
    dlclose(core);
}

- (void)pressPad:(UIButton *)button
{
    _held |= 1u << button.tag;
    button.backgroundColor = UIColor.systemBlueColor;
    [self sendPad];
}

- (void)releasePad:(UIButton *)button
{
    _held &= ~(1u << button.tag);
    button.backgroundColor = [UIColor colorWithWhite:0.22 alpha:1];
    [self sendPad];
}

- (void)resetPad
{
    if (!_trackpad.hidden || _mouseHeld) {
        _mouseHeld = 0;
        for (unsigned i = 0; i < 2; i++)
            _mouseButtons[i].backgroundColor = [UIColor colorWithWhite:0.24 alpha:1];
        [self sendMouseX:0 y:0 reset:YES];
    }
    if (!_held) return;
    _held = 0;
    for (unsigned i = 0; i < 6; i++) _pad[i].backgroundColor = [UIColor colorWithWhite:0.22 alpha:1];
    [self sendPad];
}

- (void)resetMachine:(UIButton *)sender
{
    [self updateDriveLabels];
    if (!sender.enabled) return;
    [self resetPad];
    command_event(CMD_EVENT_RESET, NULL);
}

- (void)updateDriveLabels
{
    void *core = x68000LoadedCore();
    int (*status)(unsigned, char *, size_t) = core ?
        (int (*)(unsigned, char *, size_t))dlsym(core, "retro_px68k_drive_status") : NULL;
    _reset.enabled = status != NULL;
    for (unsigned i = 0; i < 2; i++) {
        char path[1024] = {0};
        int result = status ? status(i, path, sizeof(path)) : 0;
        NSString *name = *path ? [NSString stringWithUTF8String:path].lastPathComponent : @"空";
        NSString *label = [NSString stringWithFormat:@"%cドライブ　%@　%@", 'A' + i,
            name, result < 0 ? @"セット失敗" : result == 1 ? @"読込中" : @"選択…"];
        [_drives[i] setTitle:label forState:UIControlStateNormal];
        _drives[i].enabled = status && result != 1;
        if (result == 1) _reset.enabled = NO;
    }
    if (core) dlclose(core);
}

- (void)updateTimer
{
    [_refresh invalidate];
    _refresh = nil;
    if (self.hidden || !self.window) { [self resetPad]; return; }
    [self updateDriveLabels];
    _refresh = [NSTimer scheduledTimerWithTimeInterval:0.5 target:self
        selector:@selector(updateDriveLabels) userInfo:nil repeats:YES];
}
- (void)setHidden:(BOOL)hidden { [super setHidden:hidden]; [self updateTimer]; }
- (void)didMoveToWindow { [super didMoveToWindow]; [self updateTimer]; }

- (void)selectImage:(UIButton *)drive
{
    _selectedDrive = drive.tag;
    UIDocumentPickerViewController *picker = [[UIDocumentPickerViewController alloc]
        initWithDocumentTypes:@[@"public.data"] inMode:UIDocumentPickerModeOpen];
    picker.delegate = self;
    NSURL *docs = [NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory
        inDomains:NSUserDomainMask].firstObject;
    picker.directoryURL = [docs URLByAppendingPathComponent:@"RetroArch/roms" isDirectory:YES];
    [self.window.rootViewController presentViewController:picker animated:YES completion:nil];
    RARCH_AUTORELEASE(picker);
}

- (void)showError:(NSString *)message
{
    UIAlertController *alert = [UIAlertController alertControllerWithTitle:@"ディスクをセットできません"
        message:message preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];
    [self.window.rootViewController presentViewController:alert animated:YES completion:nil];
}

- (void)documentPicker:(UIDocumentPickerViewController *)picker didPickDocumentsAtURLs:(NSArray<NSURL *> *)urls
{
    NSURL *source = urls.firstObject;
    if (!source) return;
    NSArray *extensions = @[@"xdf", @"dim", @"d88", @"88d", @"hdm", @"img", @"dup", @"2hd"];
    if (![extensions containsObject:source.pathExtension.lowercaseString]) {
        [self showError:@"XDF・DIM・D88などのフロッピーイメージを選んでください。"];
        return;
    }
    NSFileManager *fm = NSFileManager.defaultManager;
    NSURL *docs = [fm URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    NSURL *image = source.URLByResolvingSymlinksInPath;
    BOOL scoped = [source startAccessingSecurityScopedResource];
    NSError *error = nil;
    if (![image.path hasPrefix:[docs.URLByResolvingSymlinksInPath.path stringByAppendingString:@"/"]]) {
        NSURL *dir = [[docs URLByAppendingPathComponent:@"RetroArch/roms"] URLByAppendingPathComponent:NSUUID.UUID.UUIDString];
        image = [dir URLByAppendingPathComponent:source.lastPathComponent];
        if ([fm createDirectoryAtURL:dir withIntermediateDirectories:YES attributes:nil error:&error]) {
            NSFileCoordinator *coord = [[NSFileCoordinator alloc] initWithFilePresenter:nil];
            __block NSError *copyError = nil;
            [coord coordinateReadingItemAtURL:source options:0 error:&error byAccessor:^(NSURL *readURL) {
                [fm copyItemAtURL:readURL toURL:image error:&copyError];
            }];
            if (!error) error = copyError;
            RARCH_AUTORELEASE(coord);
        }
    }
    if (scoped) [source stopAccessingSecurityScopedResource];
    if (error) { [self showError:error.localizedDescription]; return; }
    void *core = x68000LoadedCore();
    bool (*mount)(unsigned, const char *) = core ?
        (bool (*)(unsigned, const char *))dlsym(core, "retro_px68k_mount") : NULL;
    BOOL queued = mount && mount((unsigned)_selectedDrive, image.fileSystemRepresentation);
    if (core) dlclose(core);
    if (!queued) [self showError:@"Human68kの起動状態とファイル名の長さを確認してください。"];
    [self updateDriveLabels];
}

- (void)layoutSubviews
{
    [super layoutSubviews];
    CGFloat width = self.bounds.size.width, height = self.bounds.size.height;
    for (unsigned i = 0; i < 2; i++)
        _drives[i].frame = CGRectMake(10, 4 + 50*i, width - 132, 48);
    _reset.frame = CGRectMake(width - 118, 4, 112, 48);
    CGFloat size = MIN(58, floor((width - 36) / 5.5)), step = size + 3;
    CGFloat x = 6, y = height - 3*step;
    _controllerMode.frame = CGRectMake(x, MAX(106, y - 58), width - 12, 38);
    CGFloat top = CGRectGetMaxY(_controllerMode.frame) + 6;
    CGFloat buttonY = height - 48;
    _trackpad.frame = CGRectMake(x, top, width - 2*x, MAX(0, buttonY - top - 5));
    CGFloat buttonWidth = (width - 2*x - 6) / 2;
    for (unsigned i = 0; i < 2; i++)
        _mouseButtons[i].frame = CGRectMake(x + i*(buttonWidth+6), buttonY, buttonWidth, 48);
    _pad[0].frame = CGRectMake(x+step, y, size, size);
    _pad[1].frame = CGRectMake(x+step, y+2*step, size, size);
    _pad[2].frame = CGRectMake(x, y+step, size, size);
    _pad[3].frame = CGRectMake(x+2*step, y+step, size, size);
    _pad[4].frame = CGRectMake(width-6-size, y+step*0.7, size, size);
    _pad[5].frame = CGRectMake(width-10-2*size, y+step*1.4, size, size);
}
@end
