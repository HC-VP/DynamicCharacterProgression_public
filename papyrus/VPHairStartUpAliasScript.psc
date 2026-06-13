Scriptname VPHairStartupAliasScript extends ReferenceAlias

Spell Property VPHairGrowthToggleSpell Auto
Spell Property VPHairUseScissorsSpell Auto


Event OnInit()
    GiveStartupSpells()
EndEvent

Event OnPlayerLoadGame()
    GiveStartupSpells()
EndEvent

Function GiveStartupSpells()
    Actor player = Game.GetPlayer()

    If !player.HasSpell(VPHairGrowthToggleSpell)
        player.AddSpell(VPHairGrowthToggleSpell, false)
        Debug.Trace("VPHair: Toggle spell added.")
    EndIf

    If !player.HasSpell(VPHairUseScissorsSpell)
        player.AddSpell(VPHairUseScissorsSpell, false)
        Debug.Trace("VPHair: Hair scissors spell added.")
    EndIf
  
EndFunction