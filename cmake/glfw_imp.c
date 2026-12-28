/* The static raylib of MSYS2 was compiled to call GLFW through its DLL: each call goes through a pointer named
   __imp_glfw..., normally filled in by the import library of that DLL. Here they point at the static GLFW instead.
   After a raylib update the linker names any that is missing. The list:
     nm libraylib.a | sed -n 's/^ *U __imp_\(glfw[A-Za-z0-9]*\)$/\1/p' | sort -u */
#define G(name) extern void name(void); void (*const __imp_##name)(void) = name;

G(glfwCreateStandardCursor) G(glfwCreateWindow) G(glfwDefaultWindowHints) G(glfwDestroyWindow)
G(glfwFocusWindow) G(glfwGetClipboardString) G(glfwGetError) G(glfwGetFramebufferSize)
G(glfwGetGamepadState) G(glfwGetJoystickName) G(glfwGetKeyName) G(glfwGetKeyScancode)
G(glfwGetMonitorName) G(glfwGetMonitorPhysicalSize) G(glfwGetMonitorPos) G(glfwGetMonitorWorkarea)
G(glfwGetMonitors) G(glfwGetPlatform) G(glfwGetPrimaryMonitor) G(glfwGetProcAddress)
G(glfwGetTime) G(glfwGetVideoMode) G(glfwGetWin32Window) G(glfwGetWindowAttrib)
G(glfwGetWindowContentScale) G(glfwGetWindowMonitor) G(glfwGetWindowPos) G(glfwHideWindow)
G(glfwIconifyWindow) G(glfwInit) G(glfwInitAllocator) G(glfwJoystickPresent)
G(glfwMakeContextCurrent) G(glfwMaximizeWindow) G(glfwPollEvents) G(glfwRawMouseMotionSupported)
G(glfwRestoreWindow) G(glfwSetCharCallback) G(glfwSetClipboardString) G(glfwSetCursor)
G(glfwSetCursorEnterCallback) G(glfwSetCursorPos) G(glfwSetCursorPosCallback) G(glfwSetDropCallback)
G(glfwSetErrorCallback) G(glfwSetFramebufferSizeCallback) G(glfwSetInputMode) G(glfwSetJoystickCallback)
G(glfwSetKeyCallback) G(glfwSetMouseButtonCallback) G(glfwSetScrollCallback) G(glfwSetWindowAttrib)
G(glfwSetWindowContentScaleCallback) G(glfwSetWindowFocusCallback) G(glfwSetWindowIcon) G(glfwSetWindowIconifyCallback)
G(glfwSetWindowMaximizeCallback) G(glfwSetWindowMonitor) G(glfwSetWindowOpacity) G(glfwSetWindowPos)
G(glfwSetWindowPosCallback) G(glfwSetWindowShouldClose) G(glfwSetWindowSize) G(glfwSetWindowSizeCallback)
G(glfwSetWindowSizeLimits) G(glfwSetWindowTitle) G(glfwShowWindow) G(glfwSwapBuffers)
G(glfwSwapInterval) G(glfwTerminate) G(glfwUpdateGamepadMappings) G(glfwWaitEvents)
G(glfwWindowHint) G(glfwWindowShouldClose)
