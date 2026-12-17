using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using UnityEditor;
using UnityEngine;
using GreatSteppe;

// The interchange basis is Unreal X = north, Y = east, Z = up. Distances are in metres.
public static class ExportSteppe
{
    const string Assets = "Assets/_Game/Data/";
    static string Dir => Path.GetFullPath("../Exchange/");
    static BinaryWriter Open(string file) => new(File.Create(Path.Combine(Dir,file)),System.Text.Encoding.UTF8);
    static void Put(BinaryWriter w, Vector3 v) { w.Write(v.z); w.Write(v.x); w.Write(v.y); }
    static void Label(BinaryWriter w,string name)
    {
        var bytes = System.Text.Encoding.UTF8.GetBytes(name);
        w.Write(bytes.Length); w.Write(bytes);
    }

    public static void Run()
    {
        var def=AssetDatabase.LoadAssetAtPath<WorldDefinition>(Assets+"World.asset");
        var kit=AssetDatabase.LoadAssetAtPath<PropLibrary>(Assets+"Environment.asset");
        if(def.size!=1024 || def.resolution!=128) throw new InvalidOperationException("Expected 384 by 384 cells");
        var geo=new Geography(def);
        var grid=new WorldGrid(def,geo);
        var land=new Landscape(def,geo,kit.terrain,grid);
        var mat=new Material(kit.nature);
        mat.SetVector("_Sun",new Vector3(-.62f,.74f,-.25f).normalized);
        var grove=new GroveRenderer(def,kit,mat);
        new Placement(def,grid,geo,land,grove);

        using(var w=Open("Terrain.bin"))
        {
            w.Write(land.Elevations.Length);
            for(int i=0;i<land.Elevations.Length;i++)
            {
                w.Write(land.Elevations[i]); w.Write(land.Heat[i]);
                var c=land.Swatches[i];
                w.Write(c.r); w.Write(c.g); w.Write(c.b); w.Write(c.a);
            }
        }
        File.WriteAllBytes(Dir+"Shadows.raw",grove.Shadow);
        var grain=(Texture2D)kit.terrain.GetTexture("_Grain");
        File.WriteAllBytes(Dir+"Grain.raw",grain.GetPixelData<byte>(0).ToArray());
        using(var w=Open("Steppe.grid"))
        {
            w.Write(0x53545001); w.Write(def.seed);
            // Only the playable part of the graded lattice is needed for camera and picking.
            for(int z=64;z<=1088;z++)
            for(int x=64;x<=1088;x++) w.Write(Mathf.Max(0,land.Elevations[z*1153+x]));
            w.Write(grid.Count);
            for(int i=0;i<grid.Count;i++)
            {
                var c=grid[i];
                w.Write((byte)c.Terrain); w.Write((byte)c.Region); w.Write((byte)c.Zone);
                w.Write(c.CanSettle); w.Write(c.Cost);
                w.Write((byte)c.Node.Type); w.Write((byte)c.Node.Level); w.Write(c.Node.Capacity);
            }
            w.Write(grid.Sites.Length);
            foreach(var s in grid.Sites)
            {
                w.Write(s.Point.x); w.Write(s.Point.y); w.Write((int)s.Tier);
                Label(w,s.Name);
            }
            w.Write(grid.Crossings.Length);
            foreach(var c in grid.Crossings) { w.Write(c.Point.x); w.Write(c.Point.y); }
        }

        using var summary = File.CreateText(Dir+"Summary.txt");
        var prefabs=kit.prefabs.Concat(kit.atlas).ToList();
        summary.WriteLine($"Seed {def.seed}, {grid.Count} cells, {grid.NodeCount} resources, {grid.Sites.Length} sites, {grid.Crossings.Length} gates, {grove.Count} instances. Peak {land.Peak}. Grain {grain.width}.");
        using var output=Open("Kit.bin");
        output.Write(prefabs.Count);
        foreach(var p in prefabs)
        {
            var mesh=p.GetComponent<MeshFilter>().sharedMesh;
            var lod=kit.trees.FirstOrDefault(t=>t.prefab==p).distant;
            Label(output,p.name);
            output.Write(lod?2:1);
            MeshData(output,mesh);
            if(lod) MeshData(output,lod);
            if(!grove.transforms.TryGetValue(p.name,out var list)) list=new();
            summary.WriteLine($"{p.name}   {list.Count} instances   {mesh.triangles.Length/3} triangles");
            output.Write(list.Count);
            foreach(var m in list)
            {
                Put(output,m.GetColumn(3));
                var q=m.rotation;
                output.Write(q.z); output.Write(q.x); output.Write(q.y); output.Write(q.w);
                Put(output,m.lossyScale);
            }
        }
    }

    static void MeshData(BinaryWriter w, Mesh m)
    {
        var pts=m.vertices; var cols=m.colors32; var normals=m.normals; var uv=m.uv;
        w.Write(pts.Length);
        for(int i=0;i<pts.Length;i++)
        {
            Put(w,pts[i]); Put(w,normals[i]);
            var c=cols[i]; w.Write(c.r); w.Write(c.g); w.Write(c.b); w.Write(c.a);
            var v=uv.Length==0?Vector2.zero:uv[i];
            w.Write(v.x); w.Write(v.y);
        }
        var tris=m.triangles;
        w.Write(tris.Length);
        foreach(int i in tris) w.Write(i);
    }
}
