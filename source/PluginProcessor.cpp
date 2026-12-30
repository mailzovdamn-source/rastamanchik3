#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {
constexpr int presetCount = 67;
struct Patch {
    const char* name;
    int wave;
    float attack, decay, sustain, release, cutoff, resonance, drive, sub, width;
    float chorus, delay, reverb, rate, depth;
};
// Fixed parameter snapshots, in existing APVTS units.
const std::array<Patch, presetCount> bank{{
    {"LEADS / Lion Cry", 1, 0.0176f, 0.1989f, 0.7152f, 0.3188f, 1093.1970f, 0.4622f, 0.1800f, 0.2691f, 0.6059f, 0.2037f, 0.4869f, 0.0770f, 4.0189f, 0.1360f},
    {"LEADS / Kingston Strings", 2, 0.0287f, 0.5306f, 0.5709f, 0.6459f, 4644.3749f, 0.4738f, 0.5006f, 0.0887f, 0.2743f, 0.4239f, 0.1281f, 0.0121f, 5.4654f, 0.0546f},
    {"LEADS / Sitar Smoke", 3, 0.0235f, 0.1257f, 0.5779f, 0.2142f, 6929.2237f, 0.4043f, 0.3476f, 0.2236f, 0.7567f, 0.4576f, 0.4148f, 0.3237f, 1.4736f, 0.2376f},
    {"LEADS / Acid Coral", 0, 0.0267f, 0.2497f, 0.3976f, 0.2761f, 716.7170f, 0.7446f, 0.5506f, 0.1710f, 0.7976f, 0.5497f, 0.1367f, 0.2053f, 5.5911f, 0.0857f},
    {"LEADS / Dub Flute", 1, 0.0265f, 1.0011f, 0.3387f, 0.2159f, 1938.0705f, 0.2549f, 0.0328f, 0.1999f, 0.9107f, 0.3878f, 0.1203f, 0.1697f, 4.8073f, 0.1135f},
    {"LEADS / Sunset Solo", 2, 0.0216f, 0.7170f, 0.9137f, 0.1276f, 868.2939f, 0.3150f, 0.2266f, 0.0275f, 0.6214f, 0.5363f, 0.5431f, 0.1251f, 1.1984f, 0.0900f},
    {"LEADS / Echo Reed", 3, 0.0108f, 0.5605f, 0.8917f, 0.4668f, 1593.0523f, 0.4708f, 0.4426f, 0.3022f, 0.7585f, 0.3145f, 0.1539f, 0.0460f, 3.9836f, 0.1073f},
    {"LEADS / Roots Wire", 0, 0.0107f, 0.5765f, 0.3132f, 0.5997f, 5134.4133f, 0.7603f, 0.4723f, 0.0675f, 0.1104f, 0.0971f, 0.1869f, 0.3279f, 5.2656f, 0.2772f},
    {"LEADS / Neon Skank", 1, 0.0125f, 0.2155f, 0.4143f, 0.1993f, 6778.8256f, 0.8862f, 0.2153f, 0.1663f, 0.7761f, 0.3975f, 0.0091f, 0.1989f, 3.3857f, 0.2810f},
    {"LEADS / Amber Glide", 2, 0.0260f, 0.5063f, 0.8014f, 0.0814f, 2482.9628f, 0.1890f, 0.4954f, 0.0481f, 0.9227f, 0.1790f, 0.2454f, 0.2480f, 2.6574f, 0.0081f},
    {"LEADS / Rasta Feedback", 3, 0.0155f, 0.8675f, 0.3892f, 0.5758f, 2150.5842f, 1.0965f, 0.3369f, 0.2278f, 0.4192f, 0.0649f, 0.0873f, 0.4002f, 5.7590f, 0.2587f},
    {"LEADS / Moon Lead", 0, 0.0222f, 0.4286f, 0.7064f, 0.3817f, 801.4563f, 0.1395f, 0.2082f, 0.2240f, 0.4260f, 0.1791f, 0.1041f, 0.3601f, 5.6149f, 0.0523f},
    {"BASS / Submarine Root", 3, 0.0072f, 0.6285f, 0.6472f, 0.1799f, 247.1527f, 0.3192f, 0.0779f, 0.0185f, 0.5899f, 0.0576f, 0.2690f, 0.0869f, 0.5034f, 0.0599f},
    {"BASS / Deep Current", 0, 0.0045f, 0.5035f, 0.7253f, 0.2520f, 119.2872f, 0.1951f, 0.4446f, 0.6202f, 0.6918f, 0.0085f, 0.1307f, 0.0623f, 1.4119f, 0.2323f},
    {"BASS / Rubber Skank", 1, 0.0109f, 0.6036f, 0.4952f, 0.2607f, 94.5248f, 0.3760f, 0.4799f, 0.5074f, 0.4424f, 0.1150f, 0.1562f, 0.0929f, 1.4065f, 0.2016f},
    {"BASS / Concrete Bass", 2, 0.0177f, 0.2393f, 0.4874f, 0.2114f, 1186.1874f, 0.2054f, 0.6119f, 0.7103f, 0.5032f, 0.0809f, 0.1912f, 0.1203f, 1.4553f, 0.1640f},
    {"BASS / Dread Growl", 3, 0.0076f, 0.4936f, 0.7644f, 0.3266f, 732.4992f, 0.2920f, 0.6355f, 0.7359f, 0.9272f, 0.0419f, 0.1485f, 0.1200f, 1.4815f, 0.1528f},
    {"BASS / Velvet Sub", 0, 0.0091f, 0.1289f, 0.2995f, 0.2094f, 365.8682f, 0.5849f, 0.8472f, 0.4184f, 0.6448f, 0.1443f, 0.1742f, 0.0808f, 0.3522f, 0.1981f},
    {"BASS / Kingston Low", 1, 0.0107f, 0.6504f, 0.8051f, 0.1391f, 938.7852f, 0.6825f, 0.3218f, 0.7439f, 0.8368f, 0.0962f, 0.2712f, 0.0587f, 0.0985f, 0.0041f},
    {"BASS / Tape Rumble", 2, 0.0100f, 0.1678f, 0.7918f, 0.3480f, 341.4180f, 0.1882f, 0.4368f, 0.3812f, 0.4823f, 0.0277f, 0.0995f, 0.1392f, 1.4017f, 0.2314f},
    {"BASS / Sine Yard", 3, 0.0048f, 0.6887f, 0.4122f, 0.1015f, 126.8895f, 0.7125f, 0.3767f, 0.0375f, 0.3329f, 0.0425f, 0.0213f, 0.1167f, 0.4335f, 0.1583f},
    {"BASS / Furnace Bass", 0, 0.0087f, 0.3607f, 0.5435f, 0.0855f, 1027.3836f, 0.6342f, 0.1134f, 0.4779f, 0.9687f, 0.0944f, 0.0313f, 0.0056f, 0.4932f, 0.2937f},
    {"BASS / Roots Bounce", 1, 0.0124f, 0.5926f, 0.7455f, 0.2929f, 194.8483f, 0.4478f, 0.6970f, 0.8774f, 0.3922f, 0.1284f, 0.0717f, 0.0055f, 1.3262f, 0.0848f},
    {"BASS / Black Reef", 2, 0.0198f, 0.5142f, 0.7596f, 0.2516f, 1840.1439f, 0.6667f, 0.1465f, 0.9960f, 0.6698f, 0.0450f, 0.0497f, 0.1228f, 1.3961f, 0.1660f},
    {"SYNTHS / Skank Organ", 3, 0.0435f, 0.5597f, 0.1202f, 0.2467f, 3382.9817f, 0.3380f, 0.1942f, 0.1636f, 0.4328f, 0.2239f, 0.2479f, 0.5163f, 2.4951f, 0.0741f},
    {"SYNTHS / Warm Clav", 3, 0.0121f, 0.5660f, 0.3359f, 1.3549f, 526.5016f, 0.5687f, 0.2027f, 0.1038f, 0.7214f, 0.3708f, 0.0555f, 0.2484f, 2.5879f, 0.0921f},
    {"SYNTHS / Dust Keys", 3, 1.1008f, 0.5265f, 0.2396f, 1.6419f, 429.6767f, 0.6157f, 0.2246f, 0.2994f, 0.2220f, 0.2167f, 0.1160f, 0.5614f, 1.2537f, 0.0598f},
    {"SYNTHS / Sunset Pad", 3, 0.0313f, 0.1761f, 0.1947f, 0.2430f, 3343.9021f, 0.6105f, 0.3145f, 0.1751f, 0.4972f, 0.4798f, 0.4115f, 0.7554f, 2.0886f, 0.1904f},
    {"SYNTHS / Coral Keys", 3, 0.0277f, 0.7885f, 0.2430f, 1.0607f, 376.1103f, 0.2901f, 0.2601f, 0.2314f, 0.1461f, 0.6177f, 0.3148f, 0.3755f, 1.3161f, 0.1637f},
    {"SYNTHS / Vinyl Organ", 3, 0.9373f, 0.7846f, 0.1508f, 0.4443f, 7439.3164f, 0.1616f, 0.1194f, 0.2937f, 0.2729f, 0.0668f, 0.2731f, 0.1412f, 0.3240f, 0.0311f},
    {"SYNTHS / Palm Chord", 3, 0.0388f, 0.0925f, 0.1780f, 0.4692f, 2993.1622f, 0.2950f, 0.0725f, 0.2854f, 0.7022f, 0.4653f, 0.0441f, 0.3988f, 2.9780f, 0.0117f},
    {"SYNTHS / Floating Tape", 3, 0.0266f, 0.3980f, 0.1991f, 0.9157f, 435.7471f, 0.5922f, 0.0262f, 0.2179f, 0.7490f, 0.5890f, 0.3273f, 0.7012f, 0.6670f, 0.0287f},
    {"SYNTHS / Dub Bell", 3, 0.9636f, 0.4779f, 0.1558f, 1.3463f, 1396.3012f, 0.2467f, 0.2468f, 0.1543f, 0.3028f, 0.5537f, 0.2400f, 0.3733f, 1.9329f, 0.0572f},
    {"SYNTHS / Moss Keys", 3, 0.0276f, 0.1645f, 0.2548f, 0.2493f, 632.4226f, 0.3040f, 0.2522f, 0.2766f, 0.1691f, 0.0105f, 0.1117f, 0.1078f, 0.7120f, 0.0545f},
    {"SYNTHS / Lagoon Pad", 3, 0.0256f, 0.4697f, 0.3504f, 0.2727f, 278.3065f, 0.4358f, 0.0873f, 0.0107f, 0.9432f, 0.6316f, 0.2257f, 0.6626f, 2.2951f, 0.1999f},
    {"SYNTHS / Golden Stab", 3, 1.3055f, 0.5586f, 0.2258f, 0.7772f, 785.5151f, 0.2360f, 0.2061f, 0.0640f, 0.7792f, 0.7462f, 0.3883f, 0.3736f, 2.0798f, 0.0904f},
    {"GUITAR FX / Wah Guitar", 2, 0.0064f, 0.5181f, 0.3303f, 0.0743f, 1952.0490f, 1.1302f, 0.5508f, 0.1677f, 0.4287f, 0.2828f, 0.0416f, 0.0246f, 3.5632f, 0.1490f},
    {"GUITAR FX / Spring Pluck", 2, 0.0170f, 0.6528f, 0.3601f, 0.3338f, 5495.4319f, 0.9020f, 0.2610f, 0.0700f, 0.8367f, 0.4822f, 0.6896f, 0.0247f, 6.0588f, 0.3391f},
    {"GUITAR FX / Tube Skank", 2, 0.0056f, 0.2572f, 0.2701f, 0.1182f, 2454.0830f, 0.7272f, 0.6497f, 0.0626f, 0.1693f, 0.5321f, 0.2067f, 0.0150f, 2.4145f, 0.8920f},
    {"GUITAR FX / Phase String", 2, 0.0092f, 0.9410f, 0.3175f, 0.1938f, 4354.4675f, 0.6066f, 0.3750f, 0.0295f, 0.5194f, 0.1448f, 0.5402f, 0.3727f, 0.9659f, 0.7312f},
    {"GUITAR FX / Flange Yard", 2, 0.0156f, 0.6527f, 0.2309f, 0.2598f, 506.0490f, 0.4883f, 0.5917f, 0.0415f, 0.2713f, 0.6150f, 0.4007f, 0.3694f, 2.2707f, 0.3765f},
    {"GUITAR FX / Muted Wah", 2, 0.0137f, 0.6498f, 0.3101f, 0.4017f, 1487.6442f, 0.5214f, 0.0755f, 0.1768f, 0.4421f, 0.3958f, 0.2750f, 0.1580f, 6.2359f, 0.8824f},
    {"GUITAR FX / Tape Guitar", 2, 0.0166f, 0.9788f, 0.3479f, 0.3472f, 1717.6948f, 0.1934f, 0.5283f, 0.0940f, 0.7038f, 0.5481f, 0.7283f, 0.3948f, 1.2868f, 0.0649f},
    {"GUITAR FX / Funk Echo", 2, 0.0176f, 0.4451f, 0.4883f, 0.4235f, 588.5931f, 0.2008f, 0.4831f, 0.1725f, 0.8913f, 0.6210f, 0.4094f, 0.2994f, 4.9200f, 0.7139f},
    {"GUITAR FX / Copper Pick", 2, 0.0083f, 0.5536f, 0.2080f, 0.3889f, 1841.8282f, 0.9951f, 0.4070f, 0.0426f, 0.5584f, 0.5836f, 0.3714f, 0.0989f, 5.0801f, 0.0570f},
    {"GUITAR FX / Dread Tremor", 2, 0.0210f, 0.5197f, 0.5054f, 0.2590f, 727.1086f, 0.1260f, 0.1248f, 0.0018f, 0.8428f, 0.3687f, 0.1940f, 0.3227f, 2.2293f, 0.7879f},
    {"GUITAR FX / Coconut Wah", 2, 0.0060f, 0.5032f, 0.2169f, 0.3845f, 1323.8353f, 1.0926f, 0.2025f, 0.0353f, 0.7767f, 0.1462f, 0.4056f, 0.1373f, 3.9163f, 0.5049f},
    {"DUB FX / Dub Siren", 1, 0.0657f, 2.3426f, 0.4409f, 2.3171f, 1251.3351f, 0.7054f, 0.4847f, 0.1270f, 0.2168f, 0.0734f, 0.5429f, 0.6555f, 4.9439f, 0.2178f},
    {"DUB FX / Laser Yard", 1, 0.0541f, 1.4746f, 0.5291f, 1.7207f, 2240.2140f, 0.8409f, 0.0772f, 0.0217f, 0.8060f, 0.5441f, 0.8732f, 0.7527f, 6.5836f, 0.7563f},
    {"DUB FX / Orbit Echo", 1, 0.0562f, 1.6583f, 0.7865f, 2.2261f, 1754.2666f, 0.7587f, 0.0936f, 0.2952f, 0.3121f, 0.2449f, 0.4484f, 0.7161f, 7.2491f, 0.6749f},
    {"DUB FX / Space Horn", 1, 0.0324f, 2.6371f, 0.3513f, 1.7804f, 1071.0170f, 0.1468f, 0.2738f, 0.0817f, 0.7685f, 0.6018f, 0.8211f, 0.8224f, 3.3860f, 0.7895f},
    {"DUB FX / Tape Ghost", 1, 0.0174f, 1.5470f, 0.2750f, 1.4852f, 4874.8187f, 0.3018f, 0.3797f, 0.1721f, 0.2643f, 0.4763f, 0.2367f, 0.0033f, 0.6143f, 0.6850f},
    {"DUB FX / Hypno Reef", 1, 0.0286f, 0.5343f, 0.3839f, 1.9908f, 5738.6885f, 0.5815f, 0.4025f, 0.2461f, 0.6391f, 0.1323f, 0.4777f, 0.7516f, 2.0404f, 0.4317f},
    {"DUB FX / Night Siren", 1, 0.0628f, 0.3669f, 0.2842f, 1.5391f, 690.8138f, 0.4956f, 0.4835f, 0.2177f, 0.3718f, 0.6177f, 0.0130f, 0.6904f, 7.6936f, 0.7338f},
    {"DUB FX / Astro Dub", 1, 0.0609f, 1.4115f, 0.5218f, 0.8477f, 10437.7246f, 0.9837f, 0.0341f, 0.1965f, 0.6630f, 0.0369f, 0.0790f, 0.9286f, 0.2469f, 0.2366f},
    {"DUB FX / Echo Chamber", 1, 0.0687f, 2.2781f, 0.3117f, 2.4441f, 9361.8309f, 0.4222f, 0.4000f, 0.0493f, 0.6552f, 0.4543f, 0.8122f, 0.6772f, 6.1132f, 0.5183f},
    {"DUB FX / Cosmic Drift", 1, 0.0612f, 1.0608f, 0.7019f, 0.2200f, 1956.7811f, 0.1527f, 0.0395f, 0.0437f, 0.7474f, 0.1166f, 0.8362f, 0.4050f, 3.2784f, 0.1587f},
    {"EXPERIMENTAL / Broken Relay", 1, 0.0094f, 0.5285f, 0.3860f, 0.3693f, 671.4527f, 0.8450f, 0.8186f, 0.3169f, 0.7946f, 0.0570f, 0.7221f, 0.5341f, 11.6381f, 0.6170f},
    {"EXPERIMENTAL / Acid Shards", 2, 0.0160f, 0.4373f, 0.3820f, 0.4090f, 200.6247f, 0.6553f, 0.8716f, 0.2069f, 0.3476f, 0.0171f, 0.4440f, 0.7948f, 2.4024f, 0.7653f},
    {"EXPERIMENTAL / Metal Bloom", 3, 0.0049f, 0.4964f, 0.2259f, 0.7673f, 8018.5062f, 0.7514f, 0.7765f, 0.4228f, 0.2063f, 0.5386f, 0.3418f, 0.0539f, 8.4204f, 0.2984f},
    {"EXPERIMENTAL / Glass Noise", 0, 0.0115f, 0.3862f, 0.2843f, 1.2130f, 194.1595f, 0.5630f, 0.3228f, 0.6130f, 0.6810f, 0.5347f, 0.3255f, 0.7150f, 3.4977f, 0.0742f},
    {"EXPERIMENTAL / Razor Pulse", 1, 0.0139f, 0.2890f, 0.4718f, 0.5454f, 1377.7745f, 0.1721f, 0.4045f, 0.5669f, 0.9349f, 0.2738f, 0.7051f, 0.2980f, 10.1069f, 0.1861f},
    {"EXPERIMENTAL / Dark Swarm", 2, 0.0134f, 0.4862f, 0.5293f, 1.4661f, 5650.5621f, 0.7190f, 0.7872f, 0.3935f, 0.7652f, 0.6092f, 0.8425f, 0.6206f, 5.4800f, 0.1522f},
    {"EXPERIMENTAL / Circuit Storm", 3, 0.0073f, 0.3033f, 0.2353f, 1.4567f, 609.6568f, 0.8525f, 0.9600f, 0.4230f, 0.8702f, 0.0361f, 0.5171f, 0.5231f, 10.8330f, 0.6633f},
    {"EXPERIMENTAL / Flux Ritual", 0, 0.0146f, 0.5116f, 0.1934f, 1.0289f, 2010.2345f, 0.2491f, 0.2992f, 0.4988f, 0.7385f, 0.3280f, 0.0785f, 0.5754f, 3.5177f, 0.0859f},
    {"EXPERIMENTAL / Crush Orbit", 1, 0.0144f, 0.0749f, 0.3434f, 1.0738f, 2165.2089f, 0.3721f, 0.6258f, 0.2799f, 0.2310f, 0.7136f, 0.0547f, 0.1180f, 2.7498f, 0.0074f},
    {"EXPERIMENTAL / Static Crown", 2, 0.0038f, 0.4487f, 0.3512f, 0.2837f, 2981.5172f, 0.2455f, 0.8660f, 0.5252f, 0.6596f, 0.2261f, 0.1791f, 0.2667f, 10.3704f, 0.4866f},
}};
}

juce::AudioProcessorValueTreeState::ParameterLayout RastamanchikAudioProcessor::createParameters() {
    using P = juce::AudioParameterFloat;
    using C = juce::AudioParameterChoice;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<P>("attack", "Attack", juce::NormalisableRange<float>(0.005f, 2.0f, 0.001f, 0.35f), 0.025f));
    p.add(std::make_unique<P>("decay", "Decay", juce::NormalisableRange<float>(0.01f, 3.0f, 0.001f, 0.4f), 0.32f));
    p.add(std::make_unique<P>("sustain", "Sustain", 0.0f, 1.0f, 0.72f));
    p.add(std::make_unique<P>("release", "Release", juce::NormalisableRange<float>(0.01f, 4.0f, 0.001f, 0.4f), 0.28f));
    p.add(std::make_unique<P>("cutoff", "Filter", juce::NormalisableRange<float>(80.0f, 16000.0f, 1.0f, 0.35f), 4800.0f));
    p.add(std::make_unique<P>("resonance", "Resonance", 0.1f, 1.2f, 0.28f));
    p.add(std::make_unique<P>("drive", "Drive", 0.0f, 1.0f, 0.25f));
    p.add(std::make_unique<P>("sub", "Sub", 0.0f, 1.0f, 0.48f));
    p.add(std::make_unique<P>("width", "Stereo Width", 0.0f, 1.0f, 0.45f));
    p.add(std::make_unique<P>("chorus", "Chorus", 0.0f, 1.0f, 0.35f));
    p.add(std::make_unique<P>("delay", "Dub Delay", 0.0f, 1.0f, 0.38f));
    p.add(std::make_unique<P>("reverb", "Reverb", 0.0f, 1.0f, 0.25f));
    p.add(std::make_unique<juce::AudioParameterBool>("chorusOn", "Chorus On", false));
    p.add(std::make_unique<juce::AudioParameterBool>("delayOn", "Delay On", false));
    p.add(std::make_unique<juce::AudioParameterBool>("reverbOn", "Reverb On", false));
    p.add(std::make_unique<P>("master", "Master", 0.0f, 1.0f, 0.72f));
    p.add(std::make_unique<P>("lfoRate", "LFO Rate", 0.05f, 12.0f, 0.8f));
    p.add(std::make_unique<P>("lfoDepth", "LFO Depth", 0.0f, 1.0f, 0.0f));
    p.add(std::make_unique<C>("wave", "Oscillator", juce::StringArray{"Saw", "Pulse", "Triangle", "Sine"}, 0));
    p.add(std::make_unique<juce::AudioParameterChoice>("voiceMode", "Voice Mode", juce::StringArray{"Mono", "Poly"}, 0));
    p.add(std::make_unique<juce::AudioParameterInt>("unisonVoices", "Unison Voices", 1, 16, 1));
    p.add(std::make_unique<P>("detuneRange", "Detune Range", 0.0f, 100.0f, 12.0f));
    p.add(std::make_unique<P>("detuneBlend", "Detune Blend", 0.0f, 1.0f, 0.5f));
    p.add(std::make_unique<P>("unisonWidth", "Unison Width", 0.0f, 1.0f, 0.5f));
    p.add(std::make_unique<P>("bendUp", "Pitch Bend Up", 0.0f, 24.0f, 2.0f));
    p.add(std::make_unique<P>("bendDown", "Pitch Bend Down", 0.0f, 24.0f, 2.0f));
    p.add(std::make_unique<C>("detuneCurve", "Detune Curve", juce::StringArray{"Linear", "Exponential", "Super"}, 0));
    p.add(std::make_unique<P>("masterTune", "Master Tune Hz", juce::NormalisableRange<float>(430.0f, 450.0f, 0.01f), 440.0f));
    p.add(std::make_unique<P>("filterAttack", "Filter Attack", juce::NormalisableRange<float>(0.005f,2.0f,0.001f,0.35f),0.025f));
    p.add(std::make_unique<P>("filterDecay", "Filter Decay", juce::NormalisableRange<float>(0.01f,3.0f,0.001f,0.4f),0.32f));
    p.add(std::make_unique<P>("filterSustain", "Filter Sustain", 0.0f,1.0f,0.5f));
    p.add(std::make_unique<P>("filterRelease", "Filter Release", juce::NormalisableRange<float>(0.01f,4.0f,0.001f,0.4f),0.28f));
    p.add(std::make_unique<P>("filterEnvAmount", "Filter Envelope Amount", -1.0f,1.0f,0.0f));
    p.add(std::make_unique<P>("phaserMix", "Phaser Mix", 0.0f,1.0f,0.0f));
    p.add(std::make_unique<P>("phaserRate", "Phaser Rate", 0.05f,10.0f,0.5f));
    p.add(std::make_unique<P>("wahAmount", "Auto Wah Amount", 0.0f,1.0f,0.0f));
    p.add(std::make_unique<P>("wahRate", "Auto Wah Rate", 0.05f,10.0f,1.2f));
    p.add(std::make_unique<P>("pitchLfo", "Pitch LFO Semitones", 0.0f,12.0f,0.0f));
    return p;
}



RastamanchikAudioProcessor::RastamanchikAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "STATE", createParameters())
{
    for (auto& sample : scopeBuffer) sample.store(0.0f, std::memory_order_relaxed);
}

const std::array<const char*, 38>& RastamanchikAudioProcessor::parameterIds() noexcept
{
    static const std::array<const char*, 38> ids{{
        "attack", "decay", "sustain", "release", "cutoff", "resonance", "drive", "sub", "width",
        "chorus", "delay", "reverb", "chorusOn", "delayOn", "reverbOn", "master", "lfoRate", "lfoDepth", "wave", "voiceMode", "unisonVoices", "detuneRange", "detuneBlend", "unisonWidth", "bendUp", "bendDown", "detuneCurve", "masterTune", "filterAttack", "filterDecay", "filterSustain", "filterRelease", "filterEnvAmount", "phaserMix", "phaserRate", "wahAmount", "wahRate", "pitchLfo"
    }};
    return ids;
}

float RastamanchikAudioProcessor::finiteOr(float value, float fallback) noexcept
{
    return std::isfinite(value) ? value : fallback;
}

float RastamanchikAudioProcessor::parameterValue(const char* id, float fallback) const noexcept
{
    if (const auto* value = parameters.getRawParameterValue(id))
        return finiteOr(value->load(std::memory_order_relaxed), fallback);
    return fallback;
}

void RastamanchikAudioProcessor::setParameterValue(const char* id, float value) noexcept
{
    if (auto* p = parameters.getParameter(id)) {
        const auto& range = p->getNormalisableRange();
        value = juce::jlimit(range.start, range.end, finiteOr(value, range.start));
        p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(value)));
    }
}

void RastamanchikAudioProcessor::resetToSafeDefaults() noexcept
{
    for (const auto* id : parameterIds())
        if (auto* p = parameters.getParameter(id)) p->setValueNotifyingHost(p->getDefaultValue());
    currentPreset.store(0, std::memory_order_relaxed);
}

int RastamanchikAudioProcessor::getNumPrograms() { return totalPresets; }
int RastamanchikAudioProcessor::getCurrentProgram()
{
    return juce::jlimit(0, totalPresets - 1, currentPreset.load(std::memory_order_relaxed));
}

bool RastamanchikAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void RastamanchikAudioProcessor::prepareToPlay(double sr, int maximumBlockSize)
{
    for (auto& channel : heldNotes) channel.fill(0);
    heldKeyCount.store(0, std::memory_order_relaxed);
    sampleRate = std::isfinite(sr) && sr >= 8000.0 && sr <= 384000.0 ? sr : 44100.0;
    const auto channels = static_cast<juce::uint32>(juce::jlimit(1, 2, getTotalNumOutputChannels()));
    const juce::dsp::ProcessSpec spec{sampleRate, static_cast<juce::uint32>(juce::jmax(1, maximumBlockSize)), channels};
    filterL.prepare({sampleRate, spec.maximumBlockSize, 1});
    filterR.prepare({sampleRate, spec.maximumBlockSize, 1});
    filterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    filterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    chorus.prepare(spec);
    phaser.prepare(spec); phaser.setDepth(0.8f); phaser.setCentreFrequency(900.0f); phaser.setFeedback(0.35f);
    wahL.prepare({sampleRate,spec.maximumBlockSize,1}); wahR.prepare({sampleRate,spec.maximumBlockSize,1});
    wahL.setType(juce::dsp::StateVariableTPTFilterType::bandpass); wahR.setType(juce::dsp::StateVariableTPTFilterType::bandpass);
    wahL.setResonance(2.0f); wahR.setResonance(2.0f);
    filterEnv.setSampleRate(sampleRate); filterEnv.reset(); wahPhase=pitchLfoPhase=0.0f;
    chorus.setCentreDelay(14.0f); chorus.setRate(0.23f); chorus.setDepth(0.18f);
    chorus.setFeedback(0.0f); chorus.setMix(1.0f);
    delay.setMaximumDelayInSamples(static_cast<int>(sampleRate * 2.0));
    delay.prepare(spec);
    delay.setDelay(static_cast<float>(sampleRate * 0.375));
    reverb.prepare(spec);
    adsr.setSampleRate(sampleRate); adsr.reset();
    for (auto& voice : voices) { voice.envelope.setSampleRate(sampleRate); voice.envelope.reset(); voice.note = -1; voice.held = false; }
    voiceAge = 0; wasPoly = false;
    oscPhaseA = oscPhaseB = phase = lfoPhase = 0.0f;
    activeNote = -1; gate = false;
    outputLevel.store(0.0f, std::memory_order_relaxed);
}

void RastamanchikAudioProcessor::setCurrentProgram(int i)
{
    if (bank.empty()) return;
    const int index=juce::jlimit(0,presetCount-1,i);
    const auto& p=bank[static_cast<size_t>(index)];
    currentPreset.store(index,std::memory_order_relaxed);
    auto set=[this](const char* id,float v) { setParameterValue(id,v); };
    // Reset all existing parameters first, so patches never inherit the previous sound.
    resetToSafeDefaults(); currentPreset.store(index,std::memory_order_relaxed);
    set("wave",static_cast<float>(p.wave));
    set("attack",p.attack); set("decay",p.decay); set("sustain",p.sustain); set("release",p.release);
    set("cutoff",p.cutoff); set("resonance",p.resonance); set("drive",p.drive); set("sub",p.sub); set("width",p.width);
    set("chorus",p.chorus); set("delay",p.delay); set("reverb",p.reverb);
    set("chorusOn",p.chorus>0.12f ? 1.0f : 0.0f); set("delayOn",p.delay>0.08f ? 1.0f : 0.0f);
    set("reverbOn",p.reverb>0.08f ? 1.0f : 0.0f);
    set("lfoRate",p.rate); set("lfoDepth",p.depth);
    set("master",0.58f); set("voiceMode",0); set("unisonVoices",1); set("detuneRange",12);
    set("detuneBlend",0.5f); set("unisonWidth",0.5f); set("bendUp",2); set("bendDown",2);
    set("detuneCurve",0); set("masterTune",440);
    // Existing factory bank uses the new modulation only on matching categories.
    const juce::String name(p.name);
    if (name.startsWith("GUITAR FX")) { set("wahAmount",0.65f); set("wahRate",1.3f); set("phaserMix",0.24f); }
    if (name.startsWith("DUB FX") || name.startsWith("EXPERIMENTAL")) { set("filterEnvAmount",0.45f); set("pitchLfo",0.7f); set("phaserMix",0.3f); }
}
const juce::String RastamanchikAudioProcessor::getProgramName(int i)
{
    if (bank.empty()) return {};
    return bank[static_cast<size_t>(juce::jlimit(0,presetCount-1,i))].name;
}
void RastamanchikAudioProcessor::copyScopeData(float* destination, int count) const noexcept
{
    if (destination == nullptr || count <= 0) return;
    const auto position = scopeWritePosition.load(std::memory_order_acquire);
    const int available = juce::jmin(count, scopeBufferSize);
    const auto first = position - static_cast<uint32_t>(available);
    for (int i = 0; i < count - available; ++i) destination[i] = 0.0f;
    for (int i = 0; i < available; ++i)
        destination[count - available + i] = scopeBuffer[(first + static_cast<uint32_t>(i)) % scopeBufferSize].load(std::memory_order_relaxed);
}

void RastamanchikAudioProcessor::applyStateSafely(const juce::ValueTree& state) noexcept
{
    try {
        if (!state.isValid() || !state.hasType(parameters.state.getType())) return;
        // Read into a temporary array first. Missing or invalid entries use defaults.
        std::array<float, 38> values{};
        const auto& ids = parameterIds();
        for (size_t i = 0; i < ids.size(); ++i) {
            auto* p = parameters.getParameter(ids[i]);
            if (p == nullptr) continue;
            values[i] = p->getDefaultValue();
            for (int child = 0; child < state.getNumChildren(); ++child) {
                const auto entry = state.getChild(child);
                if (entry.getProperty("id").toString() != ids[i] || !entry.hasProperty("value")) continue;
                const auto raw = entry.getProperty("value");
                const auto str = raw.toString().trim();
                if (str.isEmpty()) break;
                const auto parsed = str.getDoubleValue();
                if (!std::isfinite(parsed)) break;
                const auto& range = p->getNormalisableRange();
                const float value = juce::jlimit(range.start, range.end, static_cast<float>(parsed));
                values[i] = juce::jlimit(0.0f, 1.0f, p->convertTo0to1(value));
                break;
            }
        }
        const int index = juce::jlimit(0, totalPresets - 1, static_cast<int>(state.getProperty("presetIndex", 0)));
        for (size_t i = 0; i < ids.size(); ++i)
            if (auto* p = parameters.getParameter(ids[i])) p->setValueNotifyingHost(values[i]);
        currentPreset.store(index, std::memory_order_relaxed);
    } catch (...) {
        // A host must never receive an exception across the plug-in boundary.
    }
}

void RastamanchikAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    try {
        auto state = parameters.copyState();
        state.setProperty("presetIndex", getCurrentProgram(), nullptr);
        state.setProperty("hudPoseX", getPoseX(), nullptr);
        state.setProperty("hudPoseY", getPoseY(), nullptr);
        if (auto xml = state.createXml()) {
            juce::MemoryBlock result;
            copyXmlToBinary(*xml, result);
            destination = std::move(result);
        }
    } catch (...) {
        destination.reset();
    }
}

void RastamanchikAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0 || sizeInBytes > 16 * 1024 * 1024) return;
    try {
        const auto xmlState = getXmlFromBinary(data, sizeInBytes);
        if (xmlState == nullptr || !xmlState->hasTagName(parameters.state.getType())) return;
        const auto state = juce::ValueTree::fromXml(*xmlState);
        if (state.isValid()) {
            applyStateSafely(state);
            const float x=static_cast<float>(state.getProperty("hudPoseX",0.0));
            const float y=static_cast<float>(state.getProperty("hudPoseY",0.0));
            setPose(std::isfinite(x) ? x : 0.0f, std::isfinite(y) ? y : 0.0f);
        }
    } catch (...) {
        // Keep the existing safe values if the state is malformed.
    }
}

void RastamanchikAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int samples = buffer.getNumSamples();
    const int channels = buffer.getNumChannels();
    if (samples <= 0 || channels <= 0 || !std::isfinite(sampleRate) || sampleRate < 8000.0) {
        buffer.clear(); return;
    }
    keyboardState.processNextMidiBuffer(midi, 0, samples, true);
    auto val = [this](const char* id, float lo, float hi, float fallback) {
        return juce::jlimit(lo, hi, parameterValue(id, fallback));
    };
    const bool poly = val("voiceMode", 0, 1, 0) > 0.5f;
    if (poly != wasPoly) {
        adsr.reset(); filterEnv.reset(); activeNote = -1; gate = false;
        for (auto& v : voices) { v.envelope.reset(); v.note = -1; v.held = false; }
        wasPoly = poly;
    }
    const juce::ADSR::Parameters env{val("attack", 0.005f, 2, 0.025f), val("decay", 0.01f, 3, 0.32f),
                                     val("sustain", 0, 1, 0.72f), val("release", 0.01f, 4, 0.28f)};
    adsr.setParameters(env);
    for (auto& v : voices) v.envelope.setParameters(env);
    for (const auto meta : midi) {
        const auto m = meta.getMessage();
        // Track physical MIDI keys separately from the audio envelope and FX tails.
        // Counts handle repeated notes and independent MIDI channels.
        int held = heldKeyCount.load(std::memory_order_relaxed);
        const int before = held;
        const int channel = juce::jlimit(0, 15, m.getChannel() - 1);
        if (m.isAllNotesOff() || m.isAllSoundOff()) {
            auto& notes = heldNotes[static_cast<size_t>(channel)];
            for (auto& count : notes) { held -= count; count = 0; }
        } else if (m.isNoteOn()) {
            auto& count = heldNotes[static_cast<size_t>(channel)][static_cast<size_t>(juce::jlimit(0, 127, m.getNoteNumber()))];
            if (count < 65535) { ++count; ++held; }
        } else if (m.isNoteOff()) {
            auto& count = heldNotes[static_cast<size_t>(channel)][static_cast<size_t>(juce::jlimit(0, 127, m.getNoteNumber()))];
            if (count > 0) { --count; --held; }
        }
        heldKeyCount.store(held, std::memory_order_relaxed);
        if (before > 0 && held == 0) releaseSerial.fetch_add(1, std::memory_order_relaxed);
        const int note = juce::jlimit(0, 127, m.getNoteNumber());
        if (m.isNoteOn()) filterEnv.noteOn();
        if (m.isNoteOff() && !hasHeldKeys()) filterEnv.noteOff();
        if (m.isPitchWheel()) pitchWheel=(static_cast<float>(m.getPitchWheelValue())-8192.0f)/8192.0f;
        if (m.isAllNotesOff() || m.isAllSoundOff()) {
            gate = false; adsr.reset(); filterEnv.reset();
            for (auto& v : voices) { v.envelope.reset(); v.held = false; v.note = -1; }
        } else if (poly) {
            if (m.isNoteOn()) {
                auto it = std::find_if(voices.begin(), voices.end(), [](const Voice& v) { return !v.envelope.isActive(); });
                if (it == voices.end()) it = std::min_element(voices.begin(), voices.end(), [](const Voice& a, const Voice& b) { return a.age < b.age; });
                it->envelope.reset(); it->note = note; it->held = true; it->age = ++voiceAge;
                it->a = it->b = it->sub = 0; it->envelope.noteOn();
            } else if (m.isNoteOff()) {
                for (auto& v : voices) if (v.note == note && v.held) { v.held = false; v.envelope.noteOff(); }
            }
        } else if (m.isNoteOn()) { activeNote = note; gate = true; adsr.noteOn(); }
        else if (m.isNoteOff() && note == activeNote) { gate = false; adsr.noteOff(); }
    }
    filterEnv.setParameters({val("filterAttack",0.005f,2,0.025f), val("filterDecay",0.01f,3,0.32f),
                             val("filterSustain",0,1,0.5f), val("filterRelease",0.01f,4,0.28f)});
    const float envAmount=val("filterEnvAmount",-1,1,0);
    const float wah=val("wahAmount",0,1,0), wahRate=val("wahRate",0.05f,10,1.2f);
    const float pitchDepth=val("pitchLfo",0,12,0);
    const float phaserMix=val("phaserMix",0,1,0), phaserRate=val("phaserRate",0.05f,10,0.5f);
    phaser.setRate(phaserRate); phaser.setMix(phaserMix);
    const int wave = juce::jlimit(0, 3, static_cast<int>(val("wave", 0, 3, 0)));
    const float rate = val("lfoRate", 0.05f, 12, 0.8f), depth = val("lfoDepth", 0, 1, 0);
    const float cutoff = val("cutoff", 80, 16000, 4800), q = val("resonance", 0.1f, 1.2f, 0.28f);
    const float drive = 1 + val("drive", 0, 1, 0.25f) * 8, subLevel = val("sub", 0, 1, 0.48f);
    const float width = val("width", 0, 1, 0.45f);
    filterL.setResonance(q); filterR.setResonance(q);
    auto osc = [wave](float ph) {
        const float s = std::sin(ph);
        switch (wave) {
            case 0: return ph / juce::MathConstants<float>::pi - 1;
            case 1: return s >= 0 ? 1.0f : -1.0f;
            case 2: return (2.0f / juce::MathConstants<float>::pi) * std::asin(juce::jlimit(-1.0f, 1.0f, s));
            default: return s;
        }
    };
    buffer.clear();
    const float nyquistLimit = static_cast<float>(sampleRate * 0.45);
    const float norm = 1.0f / juce::jmax(0.001f, std::tanh(drive));
    const float twoPi = juce::MathConstants<float>::twoPi;
    auto increment = [this](int note) { return juce::MathConstants<float>::twoPi * static_cast<float>(juce::MidiMessage::getMidiNoteInHertz(juce::jlimit(0,127,note))) / static_cast<float>(sampleRate); };
    const int unison=juce::jlimit(1,16,static_cast<int>(val("unisonVoices",1,16,1)));
    const float detune=val("detuneRange",0,100,12)*0.01f;
    const float blend=val("detuneBlend",0,1,0.5f), spread=val("unisonWidth",0,1,0.5f);
    const int curve=static_cast<int>(val("detuneCurve",0,2,0));
    const float bend=pitchWheel >= 0 ? pitchWheel*val("bendUp",0,24,2) : pitchWheel*val("bendDown",0,24,2);
    const float bendRatio=std::pow(2.0f,bend/12.0f) * (val("masterTune",430,450,440)/440.0f);
    const float monoInc = increment(activeNote < 0 ? 33 : activeNote)*bendRatio;
    std::array<float, 8> increments{};
    if (poly) for (size_t v = 0; v < voices.size(); ++v) increments[v] = increment(juce::jmax(0,voices[v].note));
    for (int i = 0; i < samples; ++i) {
        const float mod = std::sin(lfoPhase);
        lfoPhase = std::fmod(lfoPhase + twoPi * rate / static_cast<float>(sampleRate), twoPi);
        const float env=filterEnv.getNextSample();
        const float fc=juce::jlimit(20.0f,nyquistLimit,cutoff*std::pow(2.0f,envAmount*env*4.0f)*(1+mod*depth*0.8f));
        pitchLfoPhase=std::fmod(pitchLfoPhase+twoPi*rate/static_cast<float>(sampleRate),twoPi);
        const float pitchMod=pitchDepth*std::sin(pitchLfoPhase);
        const float pitchScale=std::pow(2.0f,pitchMod/12.0f) * (poly ? bendRatio : 1.0f);
        wahPhase=std::fmod(wahPhase+twoPi*wahRate/static_cast<float>(sampleRate),twoPi);
        const float wahFc=juce::jlimit(80.0f,nyquistLimit,950.0f*std::pow(2.0f,1.8f*std::sin(wahPhase)));
        wahL.setCutoffFrequency(wahFc); wahR.setCutoffFrequency(wahFc);
        filterL.setCutoffFrequency(fc); filterR.setCutoffFrequency(fc);
        float left = 0, right = 0;
        auto render = [&](size_t voiceIndex, float inc, float e) {
            auto& bank=unisonPhases[voiceIndex];
            for (int u=0;u<unison;++u) {
                const float pan=unison==1 ? 0.0f : 2.0f*static_cast<float>(u)/static_cast<float>(unison-1)-1.0f;
                float shaped=pan;
                if (curve==1) shaped=std::copysign(pan*pan,pan);
                if (curve==2) shaped=std::copysign(std::pow(std::abs(pan),0.5f),pan);
                const float step=inc*pitchScale*std::pow(2.0f,shaped*detune/12.0f);
                auto& p=bank[static_cast<size_t>(u)];
                const float x=osc(p.a), y=osc(p.b), z=std::sin(p.sub)*subLevel*0.52f;
                p.a=std::fmod(p.a+step,twoPi); p.b=std::fmod(p.b+step*1.003f,twoPi); p.sub=std::fmod(p.sub+step*0.5f,twoPi);
                const float weight=(unison==1 ? 1.0f : (u==0 ? 1.0f-blend*0.5f : blend+0.1f))/static_cast<float>(unison==1 ? 1 : 1+unison/2);
                const float l=(x*0.54f+y*0.23f+z)*e*weight, r=(x*0.23f+y*0.54f+z)*e*weight;
                left+=l*(1.0f-pan*spread*0.5f); right+=r*(1.0f+pan*spread*0.5f);
            }
        };
        if (poly) {
            for (size_t v=0;v<voices.size();++v) if (voices[v].envelope.isActive())
                render(v,increments[v],voices[v].envelope.getNextSample());
        } else render(8,monoInc,adsr.getNextSample());
        const float l = filterL.processSample(0,std::tanh(left * drive) * norm);
        const float r = filterR.processSample(0,std::tanh(right * drive) * norm);
        const float mid = (l+r)*0.5f, side = (l-r)*0.5f*width;
        float outL=mid+side, outR=mid-side;
        if (wah>0.001f) {
            outL=outL*(1-wah)+wahL.processSample(0,outL)*wah;
            outR=outR*(1-wah)+wahR.processSample(0,outR)*wah;
        }
        buffer.setSample(0,i,outL);
        if (channels > 1) buffer.setSample(1,i,outR);
    }
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    if (phaserMix>0.001f) phaser.process(ctx);
    const float ch = val("chorusOn", 0, 1, 0) > 0.5f ? val("chorus", 0, 1, 0) : 0;
    const float dl = val("delayOn", 0, 1, 0) > 0.5f ? val("delay", 0, 1, 0) : 0;
    const float rv = val("reverbOn", 0, 1, 0) > 0.5f ? val("reverb", 0, 1, 0) : 0;
    if (ch > 0.001f) { chorus.setMix(ch); chorus.process(ctx); }
    // Advance the delay even when bypassed, using only the prepared channels.
    const int delayChannels = juce::jmin(channels, 2);
    for (int c = 0; c < delayChannels; ++c)
        for (int i = 0; i < samples; ++i) {
            const float dry = buffer.getSample(c, i);
            const float wet = delay.popSample(c);
            delay.pushSample(c, dry + wet * 0.42f);
            buffer.setSample(c, i, dry + wet * dl * 0.5f);
        }
    if (rv > 0.001f) {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = 0.55f; rp.damping = 0.5f; rp.wetLevel = rv * 0.35f; rp.dryLevel = 1;
        reverb.setParameters(rp); reverb.process(ctx);
    }
    buffer.applyGain(val("master", 0, 1, 0.72f));
    float peak = 0;
    auto position = scopeWritePosition.load(std::memory_order_relaxed);
    for (int i = 0; i < samples; ++i) {
        float mono = 0;
        for (int c = 0; c < channels; ++c) {
            float x = buffer.getSample(c, i);
            if (!std::isfinite(x)) { x = 0; buffer.setSample(c, i, x); }
            peak = juce::jmax(peak, std::abs(x)); mono += x;
        }
        scopeBuffer[position % scopeBufferSize].store(mono / static_cast<float>(channels), std::memory_order_relaxed);
        ++position;
    }
    scopeWritePosition.store(position, std::memory_order_release);
    outputLevel.store(peak, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* RastamanchikAudioProcessor::createEditor() { return new RastamanchikAudioProcessorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RastamanchikAudioProcessor(); }
