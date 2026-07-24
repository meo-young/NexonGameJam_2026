// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class NexonGameJam : ModuleRules
{
	public NexonGameJam(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", 
			"CoreUObject", 
			"Engine", 
			"Slate",
			"SlateCore",
			"InputCore", 
			"EnhancedInput",
			"Paper2D",
			"PaperZD",
			"UMG",
			"HTTP",
			"Json",
			"DeveloperSettings"
		});
		
		PublicIncludePaths.AddRange(new string[] { "NexonGameJam" });

		PrivateDependencyModuleNames.AddRange(new string[] {  });

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			bEnableExceptions = true;
			bUseRTTI = true;

			string MongoRoot = Path.GetFullPath(
				Path.Combine(ModuleDirectory, "../../vcpkg_installed/x64-windows")
			);
			string MongoIncludePath = Path.Combine(MongoRoot, "include");
			string MongoLibraryPath = Path.Combine(MongoRoot, "lib");
			string MongoBinaryPath = Path.Combine(MongoRoot, "bin");

			if (!Directory.Exists(MongoRoot))
			{
				throw new BuildException(
					"MongoDB C++ driver가 설치되지 않았습니다. 프로젝트 루트에서 vcpkg install을 실행하세요."
				);
			}

			PublicSystemIncludePaths.AddRange(new string[]
			{
				MongoIncludePath,
				Path.Combine(MongoIncludePath, "bsoncxx", "v_noabi"),
				Path.Combine(MongoIncludePath, "mongocxx", "v_noabi")
			});

			string[] MongoLibraries =
			{
				"bson2.dll.lib",
				"bsoncxx1-v1-rhi-md.lib",
				"mongoc2.dll.lib",
				"mongocxx1-v1-rhi-md.lib",
				"utf8proc.lib",
				"z.lib"
			};

			foreach (string LibraryName in MongoLibraries)
			{
				PublicAdditionalLibraries.Add(Path.Combine(MongoLibraryPath, LibraryName));
			}

			string[] MongoRuntimeLibraries =
			{
				"bson2.dll",
				"bsoncxx1-v1-rhi-md.dll",
				"mongoc2.dll",
				"mongocxx1-v1-rhi-md.dll",
				"utf8proc.dll",
				"z.dll"
			};

			foreach (string DllName in MongoRuntimeLibraries)
			{
				string DllPath = Path.Combine(MongoBinaryPath, DllName);
				PublicDelayLoadDLLs.Add(DllName);
				RuntimeDependencies.Add(
					"$(TargetOutputDir)/" + DllName,
					DllPath,
					StagedFileType.NonUFS
				);
			}
		}

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
