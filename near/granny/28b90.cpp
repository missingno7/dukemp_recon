// granny 0x28b90, image_loader.cpp (between 0x28850 and 0x28fe0): 1098 bytes, 27 differ, agree 0.972; 35 attempts and an automatic search: in the first block the original calls the deleting destructor of the texture (0x1b1b0), ours inlines it as both do in the second block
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

