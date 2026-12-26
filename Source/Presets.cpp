#include "Presets.h"

static juce::String u (const char* s) { return juce::String::fromUTF8 (s); }

const juce::StringArray& presetCategories()
{
    static const juce::StringArray c {
        u("Bachata Clásica"), "Bachata Moderna", "Requinto", "Guitarra Aguda", "Guitarra Fina",
        u("Guitarra Rítmica"), u("Guitarra Acústica"), u("Guitarra Eléctrica"), "Guitarra Nylon",
        "Guitarra Criolla", u("Románticas"), u("Acompañamiento"), "Arpegio", u("Melódicas"), "Bachata Dominicana" };
    return c;
}

const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> all = []
    {
        // brillo, sostenido, pua, caja, Hz caja, doble, saturacion, reverb, low, mid, high, presence, chorus
        const float base[15][13] = {
            { 62, 3.5f, 16, 55, 110,  4,  0, 18, -2,  0,  2,  1,  0 },
            { 76, 4.0f, 13, 40, 125,  7,  8, 24, -3, -2,  3,  3, 28 },
            { 82, 3.0f, 10, 30, 160,  5,  5, 22, -5,  0,  3,  5, 12 },
            { 90, 2.6f,  9, 25, 190,  3,  0, 18, -7, -1,  5,  4,  0 },
            { 84, 3.2f, 22, 20, 175,  0,  0, 20, -6, -3,  4,  2,  8 },
            { 58, 1.6f, 20, 60, 105,  6,  0, 12,  1,  1,  1,  0,  0 },
            { 66, 5.0f, 18, 75,  98,  0,  0, 22,  2, -2,  2,  1,  0 },
            { 72, 7.0f, 12, 10, 240,  0, 45, 20,  0,  2,  0,  2, 20 },
            { 40, 3.0f, 26, 65, 102,  0,  0, 20,  2,  0, -2, -1,  0 },
            { 52, 3.4f, 21, 70,  92,  8,  0, 25,  3,  1, -1,  0,  0 },
            { 46, 6.0f, 28, 55, 112,  5,  0, 45,  1, -1, -1,  0, 22 },
            { 50, 2.2f, 30, 50, 118,  3,  0, 15, -1, -3,  0, -2,  0 },
            { 68, 5.5f, 19, 45, 130,  2,  0, 30, -1, -1,  2,  1, 15 },
            { 70, 4.5f, 15, 40, 145,  6, 10, 28, -3,  2,  1,  3, 10 },
            { 74, 3.3f, 12, 45, 135, 10,  4, 20, -3,  1,  3,  4, 15 } };

        const char* prefix[15] = { "Clásica", "Moderna", "Requinto", "Aguda", "Fina", "Rítmica", "Acústica",
            "Eléctrica", "Nylon", "Criolla", "Romántica", "Acompañante", "Arpegio", "Melódica", "Quisqueya" };

        struct Mod { const char* id; float v; bool add; };
        struct Art { const char* name; std::vector<Mod> mods; };
        const std::vector<Art> arts {
            { "Natural",        {} },
            { "Yema Suave",     { {"bright",-28,true}, {"noise",5,false}, {"attack",14,false}, {"pick",30,false} } },
            { "Púa Firme",      { {"bright",14,true}, {"noise",70,false}, {"dynamics",45,false} } },
            { "Uña Brillante",  { {"bright",22,true}, {"noise",45,false}, {"presence",3,true} } },
            { "Al Puente",      { {"pick",6,false}, {"body",-20,true}, {"mid",3,true} } },
            { "En la Boca",     { {"pick",33,false}, {"body",25,true}, {"bright",-10,true} } },
            { "Al Diapasón",    { {"pick",46,false}, {"bright",-14,true}, {"low",2,true} } },
            { "Apagada",        { {"mute",85,false}, {"release",60,false}, {"noise",55,false} } },
            { "Media Sordina",  { {"mute",50,false}, {"release",110,false} } },
            { "Armónicos",      { {"harmonic",1,false}, {"decay",2,true}, {"reverb",15,true} } },
            { "Doble Cuerda",   { {"course",13,false} } },
            { "Doce Cuerdas",   { {"course",9,false}, {"octave",65,false} } },
            { "Octavada",       { {"octave",90,false}, {"course",3,false} } },
            { "Picada Corta",   { {"decay",0.7f,false}, {"release",40,false}, {"noise",60,false} } },
            { "Sostenida",      { {"decay",4,true}, {"release",900,false}, {"dynamics",55,false} } },
            { "Cristal",        { {"bright",96,false}, {"high",4,true}, {"low",-3,true}, {"chorus",18,false} } },
            { "Terciopelo",     { {"bright",28,false}, {"high",-4,true}, {"low",2,true}, {"attack",25,false} } },
            { "de Amargue",     { {"delay",20,false}, {"delayDiv",1,false}, {"reverb",18,true}, {"mid",3,true} } },
            { "Serenata",       { {"reverb",55,false}, {"reverbType",2,false}, {"release",700,false} } },
            { "Eco del Cibao",  { {"delay",38,false}, {"delayDiv",0,false}, {"feedback",48,false} } },
            { "Coro Caribe",    { {"chorus",62,false}, {"course",6,true} } },
            { "Seca de Estudio",{ {"reverb",0,false}, {"reverbType",1,false}, {"delay",0,false}, {"dynamics",40,false} } },
            { "Flanger Tropical",{ {"flanger",55,false}, {"bright",8,true} } },
            { "Phaser Nocturno",{ {"phaser",60,false}, {"reverb",10,true} } } };

        const char* ids[13] = { "bright","decay","pick","body","bodyFreq","course","drive","reverb","low","mid","high","presence","chorus" };
        std::vector<Preset> list;

        for (int c = 0; c < 15; ++c)
            for (int a = 0; a < (int) arts.size(); ++a)
            {
                Preset p { u(prefix[c]) + " " + u(arts[(size_t) a].name), c, {
                    {"tone",0}, {"attack",1}, {"release",250}, {"feedback",30}, {"delay",0}, {"delayDiv",1},
                    {"flanger",0}, {"phaser",0}, {"dynamics",20}, {"octave",0}, {"mute",0}, {"noise",25},
                    {"harmonic",0}, {"reverbType",0}, {"eqOn",1}, {"reverbOn",1}, {"delayOn",1},
                    {"chorusOn",1}, {"flangerOn",1}, {"phaserOn",1}, {"dynOn",1} } };

                for (int i = 0; i < 13; ++i)
                    p.values[ids[i]] = base[c][i];
                for (auto& m : arts[(size_t) a].mods)
                    p.values[m.id] = m.add ? p.values[m.id] + m.v : m.v;

                p.values["arpDir"]  = (float) (c == 12 ? a % 5 : 4);
                p.values["arpRate"] = (float) (c == 12 ? 1 + a % 4 : 3);
                list.push_back (std::move (p));
            }
        return list;
    }();
    return all;
}
