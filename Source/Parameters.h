#pragma once
#include <JuceHeader.h>

// id, nombre visible, minimo, maximo, valor inicial, unidad
#define GRD_FLOATS(X) \
 X(volume,"Volumen",-40,12,0,"dB") X(pan,"Paneo",-1,1,0,"") X(tone,"Tono",-12,12,0,"st") \
 X(attack,"Ataque",0,300,1,"ms") X(release,"Liberacion",20,3000,250,"ms") X(velocity,"Velocidad",0,100,100,"%") \
 X(low,"Low",-12,12,0,"dB") X(mid,"Mid",-12,12,0,"dB") X(high,"High",-12,12,0,"dB") X(presence,"Presence",-12,12,0,"dB") \
 X(reverb,"Reverb",0,100,20,"%") X(delay,"Delay",0,100,0,"%") X(feedback,"Delay Repeticion",0,85,30,"%") \
 X(chorus,"Chorus",0,100,0,"%") X(flanger,"Flanger",0,100,0,"%") X(phaser,"Phaser",0,100,0,"%") \
 X(dynamics,"Dinamica",0,100,20,"%") \
 X(bright,"Brillo",0,100,60,"%") X(decay,"Sostenido",0.2f,12,4,"s") X(pick,"Posicion de Pua",5,50,18,"%") \
 X(body,"Caja",0,100,50,"%") X(bodyFreq,"Frecuencia de Caja",70,320,110,"Hz") X(course,"Doble Cuerda",0,30,0,"cent") \
 X(octave,"Octava",0,100,0,"%") X(mute,"Apagado",0,100,0,"%") X(drive,"Saturacion",0,100,0,"%") \
 X(noise,"Ruido de Pua",0,100,25,"%") X(harmonic,"Armonicos",0,1,0,"") \
 X(arpGate,"Arp Duracion",10,100,75,"%")

#define GRD_CHOICES(X) \
 X(reverbType,"Tipo de Reverb",0,"Sala","Estudio","Salon","Iglesia") \
 X(delayDiv,"Tiempo de Delay",1,"1/4","1/8 D","1/8","1/16","1/4 T","350 ms") \
 X(mode,"Modo de Toque",0,"Normal","Arpegiador") \
 X(arpRate,"Arp Division",3,"1/4","1/8","1/8 T","1/16","1/16 T","1/32") \
 X(arpDir,"Arp Direccion",4,"Arriba","Abajo","Ida y vuelta","Aleatorio","Bachata") \
 X(arpOct,"Arp Octavas",0,"1","2","3")

#define GRD_BOOLS(X) \
 X(eqOn,"EQ activo",true) X(reverbOn,"Reverb activo",true) X(delayOn,"Delay activo",true) \
 X(chorusOn,"Chorus activo",true) X(flangerOn,"Flanger activo",true) X(phaserOn,"Phaser activo",true) \
 X(dynOn,"Dinamica activa",true)

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
