// granny.dll 0x282d0-0x28850. File and function names are ours.
#include "granny/section_0304.h"
#include "granny/texture_store.h"
#include "granny/vector_types.h"

static uint32 GetGain(uint32 From, uint32 To);
static uint32 GetLoss(uint32 From, uint32 To);
static uint32 GetDistance(uint32 A, uint32 B);
static uint32 RoundUp4(uint32 Size);

// The larger, the worse: lost bits count more than wasted ones, and those more than a different order of the channels.
uint32 texture_store::GetDifference(image_layout const &From, image_layout const &To)
{
	uint32 ChannelWeights[4] = {10, 25, 5, 2};
	uint32 Result = (From.Kind != To.Kind) * 1000000000;
	Result += (From.Bits[3] > 0 && To.Bits[3] == 0) * 100000000;
	for (uint32 Channel = 0; Channel < 4; ++Channel) {
		uint32 Weight = ChannelWeights[Channel];
		Result += GetLoss(From.Bits[Channel], To.Bits[Channel]) * Weight * 200000;
		Result += GetGain(From.Bits[Channel], To.Bits[Channel]) * Weight * 500;
		Result += GetDistance(From.Shift[Channel], To.Shift[Channel]) * Weight;
	}
	return Result;
}

static uint32 GetGain(uint32 From, uint32 To) { return To > From ? To - From : 0; }

static uint32 GetLoss(uint32 From, uint32 To) { return From > To ? From - To : 0; }

static uint32 GetDistance(uint32 A, uint32 B) { return A > B ? A - B : B - A; }

static uint32 RoundUp4(uint32 Size) { return (Size + 3) & ~3; }

bool texture_store::Load(texture const &Image, image_layout &Layout, owned_pointer<uint8> &Pixels)
{
	bool Result = false;
	texture_data const &Data = Image.Data;
	uint8 const *Source = Image.Pixels.GetPointer();
	image_layout Found;
	cas::texture_handler *Reader = Handler->GetLayoutAs(Data, Source, Layout, Found);
	if (Reader) {
		bool Same = IsSameLayout(Layout, Found);
		owned_pointer<uint8> Buffer;
		uint8 *To;
		if (Same) {
			Layout.Size = Found.Size;
			Pixels.Exchange(new uint8[RoundUp4(Found.Size)], true);
			To = Pixels.GetPointer();
		} else {
			Buffer.Exchange(new uint8[Found.Stride * Found.Height], true);
			To = Buffer.GetPointer();
			Layout.Size = Layout.Stride * Layout.Height;
			Pixels.Exchange(new uint8[RoundUp4(Layout.Size) + 4], true);
		}
		if (Reader->Convert(Data, Source, Found, To)) {
			if (Same) {
				Result = true;
			} else if (Converter->Convert(Found, To, Layout, Pixels.GetPointer())) {
				Result = true;
			}
		}
	}
	return Result;
}

struct section_0300_data {
	uint32 Number;                                               // 0x00
	uint32 Name;                                                 // 0x04, numbers of texts
	uint32 FileName;                                             // 0x08
	uint32 Description;                                          // 0x0c
	uint32 Width;                                                // 0x10
	uint32 Height;                                               // 0x14
	uint32 Kind;                                                 // 0x18
	uint32 Size;                                                 // 0x1c
	uint8 Pixels[1];                                             // 0x20
};

bool texture_store::Read(section const &Section, texture_map &Map)
{
	bool Result = true;
	for (section At = Section; At.IsValid(); ++At) {
		if (At.GetType() == 0xca5e0300) {
			Result = false;
			section_0300_data const *Source = (section_0300_data const *)At.GetData();
			string Name(Section.GetString(Source->Name));
			string FileName(Section.GetString(Source->FileName));
			string Description(Section.GetString(Source->Description));
			texture_data Data;
			Data.Name = Name.GetText();
			Data.FileName = FileName.GetText();
			Data.Description = Description.GetText();
			Data.Kind = Source->Kind;
			Data.Width = Source->Width;
			Data.Height = Source->Height;
			Data.Size = Source->Size;
			uint32 Size = Data.Size;
			owned_pointer<uint8> Pixels;
			if (Size) {
				uint8 const *From = Source->Pixels;
				Pixels.Exchange(new uint8[Size], true);
				MemoryCopy(Pixels.GetPointer(), From, Size);
			}
			image_layout Layout;
			if (Handler->GetLayout(Data, Pixels.GetPointer(), Layout)) {
				owned_pointer<texture> Texture(true, false, new texture(Name, FileName, Description, Layout, Data, Pixels));
				reference<texture> Reference = Textures->Add(Texture);
				if (Map.Add(Source->Number, Reference)) {
					Result = true;
				}
			}
		}
	}
	return Result;
}

static char const *const ObjectNameKey = "__ObjectName";
static char const *const FileNameKey = "__FileName";
static char const *const DescriptionKey = "__Description";

bool texture_store::Read(granny_file &File, texture_map &Map)
{
	bool Result = false;
	for (uint32 Index = 0; Index < File.GetTextureCount(); ++Index) {
		section_0304_part *Part = File.GetTexture(Index);
		if (Part->GetCount()) {
			string Name(FindStandardValue(File, Part->GetNumbers(), ObjectNameKey));
			string FileName(FindStandardValue(File, Part->GetNumbers(), FileNameKey));
			string Description(FindStandardValue(File, Part->GetNumbers(), DescriptionKey));
			section_0303 *Source = Part->GetPart(0);
			texture_data Data;
			Data.Name = Name.GetText();
			Data.FileName = FileName.GetText();
			Data.Description = Description.GetText();
			Data.Kind = Source->Get8();
			Data.Width = Source->Get0();
			Data.Height = Source->Get4();
			Data.Size = Source->GetRestSize();
			uint32 Size = Data.Size;
			owned_pointer<uint8> Pixels;
			if (Size) {
				Pixels.Exchange(new uint8[Size], true);
				MemoryCopy(Pixels.GetPointer(), Source->GetRest(), Size);
			}
			image_layout Layout;
			if (!Handler->GetLayout(Data, Pixels.GetPointer(), Layout)) {
				Pixels.Exchange(0, false);
			}
			owned_pointer<texture> Texture(true, false, new texture(Name, FileName, Description, Layout, Data, Pixels));
			reference<texture> Reference = Textures->Add(Texture);
			if (Map.Add(Index, Reference)) {
				Result = true;
			}
		} else {
			owned_pointer<texture> Texture(true, false, new texture);
			reference<texture> Reference = Textures->Add(Texture);
			Map.Add(Index, Reference);
		}
	}
	return Result;
}

texture_store::texture_store(collection<texture> *NewTextures, cas::texture_handler *NewHandler, cas::texture_converter *NewConverter)
	: Textures(NewTextures), Handler(NewHandler), Converter(NewConverter)
{
}
