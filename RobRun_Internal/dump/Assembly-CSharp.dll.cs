// TypeDefIndex: 37232 Token: 0x2000001
class .<Module> {
}

// TypeDefIndex: 37233 Token: 0x2000002
class .CinematicBarsView : UnityEngine.MonoBehaviour {
    UnityEngine.RectTransform _top; // 0x20
    UnityEngine.RectTransform _bottom; // 0x28
    float& _targetAspect; // 0x30
    float& _maxBar; // 0x34
    float& _amount; // 0x38
    UnityEngine.Playables.PlayableDirector _director; // 0x40
    Cinemachine.CinemachineVirtualCamera _exitCamera; // 0x48
    float& _fadeIn; // 0x50
    float& _fadeOut; // 0x54
    float& _smoothTime; // 0x58
    UnityEngine.DrivenTransformProperties& DrivenProperties; // 0x0
    UnityEngine.RectTransform _rect; // 0x60
    UnityEngine.DrivenRectTransformTracker& _tracker; // 0x68
    float& _appliedHeight; // 0x6c
    float& _height; // 0x70
    float& _heightVelocity; // 0x74
    bool& _isFadingOut; // 0x78
    System.Nullable`1<...>& _hideTime; // 0x80
    // RVA: 0x901900 VA: 0x180901900 Token: 0x6000001 Flags: 0x81
    void& OnEnable();
    // RVA: 0x9018f0 VA: 0x1809018f0 Token: 0x6000002 Flags: 0x81
    void& OnDisable();
    // RVA: 0x9018e0 VA: 0x1809018e0 Token: 0x6000003 Flags: 0x81
    void& LateUpdate();
    // RVA: 0x901a70 VA: 0x180901a70 Token: 0x6000004 Flags: 0x81
    void& OnRectTransformDimensionsChange();
    // RVA: 0x901a80 VA: 0x180901a80 Token: 0x6000005 Flags: 0x81
    void& Refresh(bool& advance);
    // RVA: 0x901070 VA: 0x180901070 Token: 0x6000006 Flags: 0x81
    float& DirectorEnvelope();
    // RVA: 0x9017e0 VA: 0x1809017e0 Token: 0x6000007 Flags: 0x81
    double& GetHideTime();
    // RVA: 0x901330 VA: 0x180901330 Token: 0x6000008 Flags: 0x81
    System.Nullable`1<...>& FindExitCameraHudTime();
    // RVA: 0x901db0 VA: 0x180901db0 Token: 0x6000009 Flags: 0x91
    void& SetBar(UnityEngine.RectTransform bar, float& minY, float& maxY);
    // RVA: 0x901ea0 VA: 0x180901ea0 Token: 0x600000a Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37234 Token: 0x2000003
class .TexturesStreamingDebugger : UnityEngine.MonoBehaviour {
    int& _byteToMegaByte; // 0x0
    TMPro.TextMeshProUGUI _texturesInfo; // 0x20
    System.Text.StringBuilder _stringBuilder; // 0x28
    // RVA: 0x902200 VA: 0x180902200 Token: 0x600000b Flags: 0x81
    void& Awake();
    // RVA: 0x902260 VA: 0x180902260 Token: 0x600000c Flags: 0x81
    void& Update();
    // RVA: 0x9026a0 VA: 0x1809026a0 Token: 0x600000d Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37235 Token: 0x2000005
class .MonoScriptData : System.ValueType {
    byte[] FilePathsData; // 0x10
    byte[] TypesData; // 0x18
    int& TotalTypes; // 0x20
    int& TotalFiles; // 0x24
    bool& IsEditorOnly; // 0x28
}

// TypeDefIndex: 37236 Token: 0x2000004
class .UnitySourceGeneratedAssemblyMonoScriptTypes_v1 : object {
    // RVA: 0x902af0 VA: 0x180902af0 Token: 0x600000e Flags: 0x91
    MonoScriptData& Get();
    // RVA: 0x7aa710 VA: 0x1807aa710 Token: 0x600000f Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37237 Token: 0x2000006
class Utils.SelectionBase : UnityEngine.MonoBehaviour {
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000010 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37238 Token: 0x2000007
class Utils.Graphy.Extension.DesiredTextureMemoryView : UnityEngine.MonoBehaviour {
    int& ByteToMegaByte; // 0x0
    TMPro.TextMeshProUGUI _text; // 0x20
    // RVA: 0x901ee0 VA: 0x180901ee0 Token: 0x6000011 Flags: 0x81
    void& Awake();
    // RVA: 0x901f30 VA: 0x180901f30 Token: 0x6000012 Flags: 0x81
    void& Update();
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000013 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37239 Token: 0x2000008
class Utils.Animations.PlayAnimationWithRandomStart : UnityEngine.MonoBehaviour {
    UnityEngine.Animation _animation; // 0x20
    bool& _useRandomStartTime; // 0x28
    float& _startTime; // 0x2c
    // RVA: 0x9020a0 VA: 0x1809020a0 Token: 0x6000014 Flags: 0x81
    void& OnEnable();
    // RVA: 0x9021f0 VA: 0x1809021f0 Token: 0x6000015 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37240 Token: 0x2000009
class ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationBehavior : UnityEngine.MonoBehaviour {
    // RVA: 0x0 VA: 0x0 Token: 0x6000016 Flags: 0xdc6
    string get_BehaviorName();
    // RVA: 0x0 VA: 0x0 Token: 0x6000017 Flags: 0x5c6
    System.Collections.IEnumerator Execute(ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationController controller);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000018 Flags: 0x1884
    void& .ctor();
}

// TypeDefIndex: 37241 Token: 0x200000b
class .<RunBehaviorRoutine>d__14 : object {
    int& <>1__state; // 0x10
    object <>2__current; // 0x18
    ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationBehavior behavior; // 0x20
    ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationController <>4__this; // 0x28
    // RVA: 0x7aa990 VA: 0x1807aa990 Token: 0x6000022 Flags: 0x1886
    void& .ctor(int& <>1__state);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x6000023 Flags: 0x1e1
    void& System.IDisposable.Dispose();
    // RVA: 0x902a20 VA: 0x180902a20 Token: 0x6000024 Flags: 0x1e1
    bool& MoveNext();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000025 Flags: 0x9e1
    object System.Collections.Generic.IEnumerator<System.Object>.get_Current();
    // RVA: 0x902ab0 VA: 0x180902ab0 Token: 0x6000026 Flags: 0x1e1
    void& System.Collections.IEnumerator.Reset();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000027 Flags: 0x9e1
    object System.Collections.IEnumerator.get_Current();
}

// TypeDefIndex: 37242 Token: 0x200000a
class ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationController : UnityEngine.MonoBehaviour {
    UnityEngine.Animator _animator; // 0x20
    UnityEngine.Transform _characterTransform; // 0x28
    ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationBehavior[] _behaviors; // 0x30
    UnityEngine.Coroutine _activeSimulation; // 0x38
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000019 Flags: 0x886
    UnityEngine.Animator get_Animator();
    // RVA: 0x7aa000 VA: 0x1807aa000 Token: 0x600001a Flags: 0x886
    UnityEngine.Transform get_CharacterTransform();
    // RVA: 0x7bb030 VA: 0x1807bb030 Token: 0x600001b Flags: 0x886
    ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationBehavior[] get_Behaviors();
    // RVA: 0x900de0 VA: 0x180900de0 Token: 0x600001c Flags: 0x81
    void& Awake();
    // RVA: 0x900de0 VA: 0x180900de0 Token: 0x600001d Flags: 0x86
    void& CollectBehaviors();
    // RVA: 0x900ec0 VA: 0x180900ec0 Token: 0x600001e Flags: 0x86
    void& RunBehavior(ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationBehavior behavior);
    // RVA: 0x901030 VA: 0x180901030 Token: 0x600001f Flags: 0x86
    void& StopActiveSimulation();
    // RVA: 0x900e30 VA: 0x180900e30 Token: 0x6000020 Flags: 0x81
    System.Collections.IEnumerator RunBehaviorRoutine(ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationBehavior behavior);
    // RVA: 0x7b78c0 VA: 0x1807b78c0 Token: 0x6000021 Flags: 0x1886
    void& .ctor();
}

// TypeDefIndex: 37243 Token: 0x200000d
class .<Execute>d__11 : object {
    int& <>1__state; // 0x10
    object <>2__current; // 0x18
    ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationController controller; // 0x20
    ContentEditor.Character.CharacterAnimatorSimulation.WalkForwardCharacterAnimatorSimulationBehavior <>4__this; // 0x28
    UnityEngine.Animator <animator>5__2; // 0x30
    float& <elapsed>5__3; // 0x38
    // RVA: 0x7aa990 VA: 0x1807aa990 Token: 0x600002c Flags: 0x1886
    void& .ctor(int& <>1__state);
    // RVA: 0x7b3360 VA: 0x1807b3360 Token: 0x600002d Flags: 0x1e1
    void& System.IDisposable.Dispose();
    // RVA: 0x902710 VA: 0x180902710 Token: 0x600002e Flags: 0x1e1
    bool& MoveNext();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x600002f Flags: 0x9e1
    object System.Collections.Generic.IEnumerator<System.Object>.get_Current();
    // RVA: 0x9029e0 VA: 0x1809029e0 Token: 0x6000030 Flags: 0x1e1
    void& System.Collections.IEnumerator.Reset();
    // RVA: 0x7e7130 VA: 0x1807e7130 Token: 0x6000031 Flags: 0x9e1
    object System.Collections.IEnumerator.get_Current();
}

// TypeDefIndex: 37244 Token: 0x200000c
class ContentEditor.Character.CharacterAnimatorSimulation.WalkForwardCharacterAnimatorSimulationBehavior : ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationBehavior {
    int& MoveSpeed; // 0x0
    int& VelocityX; // 0x4
    int& VelocityY; // 0x8
    int& MovementInputActive; // 0xc
    int& StartStopMode; // 0x10
    int& Grounded; // 0x14
    string _behaviorName; // 0x20
    float& _duration; // 0x28
    float& _animationSpeed; // 0x2c
    // RVA: 0x7ab150 VA: 0x1807ab150 Token: 0x6000028 Flags: 0x8c6
    string get_BehaviorName();
    // RVA: 0x902bd0 VA: 0x180902bd0 Token: 0x6000029 Flags: 0xc6
    System.Collections.IEnumerator Execute(ContentEditor.Character.CharacterAnimatorSimulation.CharacterAnimatorSimulationController controller);
    // RVA: 0x902d90 VA: 0x180902d90 Token: 0x600002a Flags: 0x1886
    void& .ctor();
    // RVA: 0x902c60 VA: 0x180902c60 Token: 0x600002b Flags: 0x1891
    void& .cctor();
}

// TypeDefIndex: 37245 Token: 0x200000f
class .__StaticArrayInitTypeSize=469 : System.ValueType {
}

// TypeDefIndex: 37246 Token: 0x2000010
class .__StaticArrayInitTypeSize=653 : System.ValueType {
}

// TypeDefIndex: 37247 Token: 0x200000e
class .<PrivateImplementationDetails> : object {
    __StaticArrayInitTypeSize=469& 1E9DF7E52BEA13CB742999B769CFBB3A1F64038781856AA0842F1D959E062575; // 0x0
    __StaticArrayInitTypeSize=653& E21EA4B5C636642E59143CDBB60FF2BFB4D92FE097B87CE43555C936C8D9CDA7; // 0x1d5
}
