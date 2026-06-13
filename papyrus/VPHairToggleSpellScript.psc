Scriptname VPHairToggleSpellScript extends ActiveMagicEffect

GlobalVariable Property VPHairGrowthEnabled Auto

Event OnEffectStart(Actor akTarget, Actor akCaster)

	If VPHairGrowthEnabled.GetValueInt() == 1
		VPHairGrowthEnabled.SetValueInt(0)
		Debug.Notification("VPHair growth disabled")
		Return
	EndIf

	If VPHairGrowthEnabled.GetValueInt() == 0
		VPHairGrowthEnabled.SetValueInt(1)
		Debug.Notification("VPHair growth enabled")
		Return
	EndIf

EndEvent