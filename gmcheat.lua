local GM = GmCheat

local function C(k) return GM.Get(k) end

local function enemy(lp, ply, allowTeam)
	if allowTeam then return true end
	return lp:Team() == 0 or ply:Team() ~= lp:Team()
end

-- отпускаем захват мыши, пока открыто ImGui-меню
hook.Add("Think", "gmcheat_cursor", function()
	gui.EnableScreenClicker(C("menu_open"))
end)

--================ ESP ================
hook.Add("PreDrawOpaqueRenderables", "gmcheat_box", function()
	if not C("esp") or not C("esp_box") then return end
	local lp = LocalPlayer()
	if not IsValid(lp) then return end

	local maxsq = C("esp_maxdist") ^ 2
	local c = C("esp_color")
	local col = Color(c.r * 255, c.g * 255, c.b * 255)

	cam.Start3D()
	for _, ply in ipairs(player.GetAll()) do
		if IsValid(ply) and ply ~= lp and ply:Alive()
		and enemy(lp, ply, C("esp_team"))
		and lp:GetPos():DistToSqr(ply:GetPos()) <= maxsq then
			render.DrawWireframeBox(ply:GetPos(), Angle(0, 0, 0),
				ply:OBBMins(), ply:OBBMaxs(), col, true)
		end
	end
	cam.End3D()
end)

hook.Add("HUDPaint", "gmcheat_text", function()
	if not C("esp") then return end
	local lp = LocalPlayer()
	if not IsValid(lp) then return end

	local eye   = EyePos()
	local maxsq = C("esp_maxdist") ^ 2

	for _, ply in ipairs(player.GetAll()) do
		if IsValid(ply) and ply ~= lp and ply:Alive()
		and enemy(lp, ply, C("esp_team"))
		and eye:DistToSqr(ply:GetPos()) <= maxsq then

			local head = ply:GetPos() + Vector(0, 0, ply:OBBMaxs().z + 10)
			local x, y = head:ToScreen()

			if x and math.abs(x) < 20000 then
				if C("esp_name") then
					draw.SimpleText(ply:Nick(), "DermaDefaultBold", x, y,
						color_white, TEXT_ALIGN_CENTER, TEXT_ALIGN_BOTTOM)
				end

				if C("esp_hp") then
					local w, h = 44, 4
					local f = math.Clamp(ply:Health() / math.max(ply:GetMaxHealth(), 1), 0, 1)
					surface.SetDrawColor(0, 0, 0, 200)
					surface.DrawRect(x - w / 2 - 1, y + 2, w + 2, h + 2)
					surface.SetDrawColor(255 * (1 - f), 255 * f, 0, 255)
					surface.DrawRect(x - w / 2, y + 3, w * f, h)
				end

				if C("esp_dist") then
					draw.SimpleText(math.Round(eye:Distance(ply:GetPos()) / 39.37) .. " m",
						"DermaDefault", x, y + 8, Color(200, 200, 200),
						TEXT_ALIGN_CENTER, TEXT_ALIGN_BOTTOM)
				end
			end
		end
	end
end)

--================ Aimbot / Bhop ================
local function FindTarget(viewang, fov)
	local lp = LocalPlayer()
	local eye = lp:EyePos()
	local best, bestd = nil, fov

	for _, ply in ipairs(player.GetAll()) do
		if IsValid(ply) and ply ~= lp and ply:Alive()
		and enemy(lp, ply, C("aim_team")) then

			local bone = ply:LookupBone("ValveBiped.Bip01_Head1")
			local pos = bone and ply:GetBonePosition(bone) or (ply:GetPos() + Vector(0, 0, 64))

			local skip = false
			if C("aim_vis") then
				local tr = util.TraceLine({
					start = eye, endpos = pos, filter = lp, mask = MASK_SHOT,
				})
				skip = tr.Hit and tr.Entity ~= ply
			end

			if not skip then
				local ang = (pos - eye):Angle()
				local dp = math.AngleDifference(viewang.p, ang.p)
				local dy = math.AngleDifference(viewang.y, ang.y)
				local d  = math.sqrt(dp * dp + dy * dy)
				if d < bestd then best, bestd = ang, d end
			end
		end
	end
	return best
end

hook.Add("CreateMove", "gmcheat_cm", function(cmd)
	local lp = LocalPlayer()
	if not IsValid(lp) or not lp:Alive() then return end

	if C("bhop") and input.IsKeyDown(KEY_SPACE) and not lp:OnGround() then
		cmd:SetButtons(bit.band(cmd:GetButtons(), bit.bnot(IN_JUMP)))
	end

	if C("aim") and (C("aim_always") or input.IsMouseDown(MOUSE_LEFT)) then
		local cur = cmd:GetViewAngles()
		local t = FindTarget(cur, C("aim_fov"))
		if t then
			local sm = C("aim_smooth")
			cmd:SetViewAngles(sm > 1 and LerpAngle(1 / sm, cur, t) or t)
		end
	end
end)
