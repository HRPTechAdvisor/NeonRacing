local players=game:GetService("Players")
local progress={}
players.PlayerAdded:Connect(function(p)
 local s=Instance.new("Folder",p)
 s.Name="leaderstats"
 local v=Instance.new("IntValue",s)
 v.Name="Laps"
 progress[p]=1
end)
players.PlayerRemoving:Connect(function(p) progress[p]=nil end)
for i=1,8 do
 local a=(i-1)*math.pi/4
 local gate=Instance.new("Part")
 gate.Anchored=true
 gate.CanCollide=false
 gate.Size=Vector3.new(20,12,4)
 gate.Position=Vector3.new(math.cos(a)*70,6,math.sin(a)*70)
 gate.Material=Enum.Material.Neon
 gate.Transparency=.5
 gate.Parent=workspace
 gate.Touched:Connect(function(hit)
 local model=hit:FindFirstAncestorOfClass("Model")
 local p=model and players:GetPlayerFromCharacter(model)
 if not p or progress[p]~=i then return end
 progress[p]=i%8+1
 if i==8 then p.leaderstats.Laps.Value+=1 end
 end)
end