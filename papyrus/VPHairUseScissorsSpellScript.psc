Scriptname VPHairUseScissorsSpellScript extends ActiveMagicEffect

MiscObject Property VPHairScissors Auto
Message Property HaircutPrompt Auto

Event OnEffectStart(Actor akTarget, Actor akCaster)

    Actor player = Game.GetPlayer()

    If player.GetItemCount(VPHairScissors) <= 0
        Debug.Notification("You need hair scissors.")
        Return
    EndIf

    Int button = HaircutPrompt.Show()

    If button == 0
        Debug.Notification("Opening RaceMenu...")
        Game.ShowRaceMenu()

    ElseIf button == 1
        Debug.Trace("VPHair: Hair+ clicked")
        Debug.Notification("VPHair: Hair+ clicked")
        VPHairGrowthNative.AdvanceHair()

    ElseIf button == 2
        Debug.Trace("VPHair: Hair- clicked")
        Debug.Notification("VPHair: Hair- clicked")
        VPHairGrowthNative.RegressHair()

    ElseIf button == 3
        Debug.Trace("VPHair: Beard+ clicked")
        Debug.Notification("VPHair: Beard+ clicked")    
        VPHairGrowthNative.AdvanceBeard()

    ElseIf button == 4
        Debug.Trace("VPHair: Beard- clicked")
        Debug.Notification("VPHair: Beard- clicked")
        VPHairGrowthNative.RegressBeard()

    ElseIf button == 5
        ; Cancel
        Return
    EndIf

EndEvent