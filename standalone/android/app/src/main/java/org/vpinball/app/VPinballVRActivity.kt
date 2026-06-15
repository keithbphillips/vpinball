package org.vpinball.app

/**
 * Immersive (VR) entry point. Horizon OS decides panel vs immersive per launched
 * component, so the app relaunches into this activity (declared with
 * com.oculus.intent.category.VR) to play a table in VR, and back into
 * VPinballActivity for the 2D table list. See VPinballManager.relaunch().
 */
class VPinballVRActivity : VPinballActivity()
