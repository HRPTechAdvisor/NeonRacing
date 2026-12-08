local Players=game:GetService("Players")
local store=game:GetService("DataStoreService"):GetDataStore("NeonRacing_v1")
local fields={"Laps"}
local loaded={}
local function load(p)
 local stats=p:WaitForChild("leaderstats",20)
 if not stats then return end
 local ok,data=pcall(function() return store:GetAsync(tostring(p.UserId)) end)
 if not ok then warn("Save load failed",p.UserId); return end
 if not p.Parent then return end
 if type(data)=="table" then
 for _,name in ipairs(fields) do
 local v=stats:FindFirstChild(name)
 if v and type(data[name])=="number" then v.Value=math.max(0,math.floor(data[name])) end
 end
 end
 loaded[p]=true
end
local function save(p)
 if not loaded[p] then return end
 local stats=p:FindFirstChild("leaderstats")
 if not stats then return end
 local data={}
 for _,name in ipairs(fields) do
 local v=stats:FindFirstChild(name)
 if v then data[name]=v.Value end
 end
 local ok,err=pcall(function() store:UpdateAsync(tostring(p.UserId),function() return data end) end)
 if not ok then warn("Save failed",err) end
end
Players.PlayerAdded:Connect(load)
Players.PlayerRemoving:Connect(function(p) save(p); loaded[p]=nil end)
for _,p in ipairs(Players:GetPlayers()) do task.spawn(load,p) end
task.spawn(function()
 while task.wait(120) do
 for _,p in ipairs(Players:GetPlayers()) do task.spawn(save,p) end
 end
end)
game:BindToClose(function()
 for _,p in ipairs(Players:GetPlayers()) do save(p) end
end)
