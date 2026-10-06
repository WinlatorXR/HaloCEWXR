using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Http;
using System.Reflection;
using System.Security.Policy;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace HWXR_ConfEdit
{
    public partial class Form1 : Form
    {
        //Quick-And-Dirty HWXR Conf Tool with web loaded FOV preset values
        List<string> fovPresets = new List<string>();
        List<string> fovNames = new List<string>();
        List<string> fovVarAs = new List<string>();
        List<string> fovVarBs = new List<string>();
        List<string> fovVarCs = new List<string>();
        List<string> fovVarDs = new List<string>();

        string fovFile = "fov.txt";
        string confFile = "config.txt";
        string handsFixFile = "handsfix.txt";
        string swapThumbsFile = "thumbflip.txt";
        string nonVRFile = "nonvr.txt";
        string altRoomscaleFile = "altroomscale.txt";

        string wxrFOVW = "104.5";
        string wxrFOVH = "104.5";

        string fovPresetURL = "https://raw.githubusercontent.com/bigelod/HaloCEWXR/refs/heads/master/Tools/ConfTool/HWXR_ConfEdit/fov_presets.txt";

        public Form1()
        {
            InitializeComponent();
        }

        private void timSaveTimer_Tick(object sender, EventArgs e)
        {
            lblSavedFOV.Visible = false;
            lblSaved.Visible = false;

            if (timSaveTimer.Enabled)
            {
                timSaveTimer.Stop();
                timSaveTimer.Enabled = false;
            }
        }

        private void Form1_Load(object sender, EventArgs e)
        {
            bool backupMethod = false;

            string rawText = "";

            try
            {
                using (var webClient = new WebClient())
                {
                    rawText = webClient.DownloadString(fovPresetURL).Replace("\n", System.Environment.NewLine);
                }
            }
            catch
            {
                backupMethod = true;
                fovPresets = new List<string>();
            }

            if (backupMethod)
            {
                if (Properties.Resources.fov_presets == null || Properties.Resources.fov_presets == "")
                {
                    //Hard code one in case of total failure
                    rawText = "";
                    fovPresets.Add("Generic,1.0,0,1.0,0");
                }
                else
                {
                    rawText = Properties.Resources.fov_presets;
                }
            }

            if (rawText != null && rawText != "")
            {
                foreach (string line in rawText.Split(new string[] { Environment.NewLine }, StringSplitOptions.None))
                {
                    if (line.Contains(","))
                    {
                        fovPresets.Add(line);
                    }
                }
            }

            foreach (string str in fovPresets)
            {
                string[] parts = str.Split(',');

                if (parts.Length >= 5)
                {
                    lstFOVPresets.Items.Add(parts[0]);
                    fovNames.Add(parts[0]);
                    fovVarAs.Add(parts[1]);
                    fovVarBs.Add(parts[2]);
                    fovVarCs.Add(parts[3]);
                    fovVarDs.Add(parts[4]);
                }
            }

            if (lstFOVPresets.Items.Count > 0) lstFOVPresets.SelectedIndex = 0;

            string handfixPath = Path.Combine(Application.StartupPath, handsFixFile);
            if (File.Exists(handfixPath))
            {
                chkHandsFix.Checked = true;
            }

            string thumbSwapPath = Path.Combine(Application.StartupPath, swapThumbsFile);
            if (File.Exists(thumbSwapPath))
            {
                chkSwapThumbs.Checked = true;
            }

            string nonVRPath = Path.Combine(Application.StartupPath, nonVRFile);
            if (File.Exists(nonVRPath))
            {
                chkSeatedNonVR.Checked = true;
            }

            string altRoomscalePath = Path.Combine(Application.StartupPath, altRoomscaleFile);
            if (File.Exists(altRoomscalePath))
            {
                chkAltRoomscaleMode.Checked = true;
            }
        }

        private void EditConfFile(string findLineText, string newValue)
        {
            try
            {
                string confPath = Path.Combine(Application.StartupPath, confFile);
                if (File.Exists(confPath))
                {
                    string[] lines = File.ReadAllLines(confPath);

                    for (int i = 0; i < lines.Length; i++)
                    {
                        if (lines[i].Contains(findLineText))
                        {
                            lines[i] = findLineText + newValue;
                        }
                    }

                    if (File.Exists(confPath + ".bak"))
                    {
                        File.Delete(confPath + ".bak");
                    }

                    File.Move(confPath, confPath + ".bak");

                    File.WriteAllLines(confPath, lines);

                    lblSaved.Visible = true;
                    timSaveTimer.Enabled = true;
                    timSaveTimer.Start();
                }
            }
            catch
            {

            }
        }

        private void ReplaceConfFileLine(string findLineText, string replaceWith, string erase = "")
        {
            try
            {
                string confPath = Path.Combine(Application.StartupPath, confFile);
                if (File.Exists(confPath))
                {
                    bool foundLine = false;

                    string[] lines = File.ReadAllLines(confPath);

                    for (int i = 0; i < lines.Length; i++)
                    {
                        if (lines[i].Contains(findLineText))
                        {
                            foundLine = true;

                            if (erase != "")
                            {
                                lines[i] = lines[i].Replace(erase, "").Replace(findLineText, replaceWith);
                            }
                            else
                            {
                                lines[i] = lines[i].Replace(findLineText, replaceWith);
                            }
                        }
                    }

                    if (foundLine)
                    {
                        if (File.Exists(confPath + ".bak"))
                        {
                            File.Delete(confPath + ".bak");
                        }

                        File.Move(confPath, confPath + ".bak");

                        File.WriteAllLines(confPath, lines);

                        lblSaved.Visible = true;
                        timSaveTimer.Enabled = true;
                        timSaveTimer.Start();
                    }
                }
            }
            catch
            {

            }
        }

        private void btnSave_Click(object sender, EventArgs e)
        {
            /*
             * Maybe in future allow these to be edited?
             *     PlasmaPistolHapticStrength = 0.6
             *     SniperRifleHapticStrength = 1
             *     PistolHapticStrength = 0.85
             *     PlasmaRifleHapticStrength = 0.6
             *     ShotgunHapticStrength = 1
             *     AssaultRifleHapticStrength = 0.7
             *     RocketLauncherHapticStrength = 1
             *     FlamethrowerHapticStrength = 0.5
             *     PlasmaCannonHapticStrength = 1
             *     NeedlerHapticStrength = 0.7
             *     FuelRodHapticStrength = 1
             */

            EditConfFile("NonstationaryBoundary = ", chkNonStationaryBoundary.Checked.ToString().ToLower());
            EditConfFile("NonstationaryWalkScale = ", tbNonStationaryScale.Value.ToString());
            EditConfFile("EnableHaptics = ", chkEnableHaptics.Checked.ToString().ToLower());
            EditConfFile("EnableButtonMelee = ", chkBtnMelee.Checked.ToString().ToLower());
            EditConfFile("MeleeSwingVelocitySensitivity = ", tbSwingSens.Value.ToString());
            EditConfFile("DisableThumbstickMovement = ", chkDisableThumbMove.Checked.ToString().ToLower());
            EditConfFile("DisableThumbstickRotation = ", chkDisableThumbTurn.Checked.ToString().ToLower());
            EditConfFile("SnapTurn = ", chkSnapTurn.Checked.ToString().ToLower());
            EditConfFile("LeftHanded = ", chkLeftHanded.Checked.ToString().ToLower());

            if (chkAER.Checked)
            {
                EditConfFile("MirrorEye = ", "1");
            }
            else if (chkSBS3D.Checked)
            {
                EditConfFile("MirrorEye = ", "2");
            }
            else
            {
                EditConfFile("MirrorEye = ", "0");
            }

            if (chkCombineReloadUse.Checked)
            {
                //Flip it negative but don't overwrite its value
                ReplaceConfFileLine("HandRelativeMovement = 0", "HandRelativeMovement = -3", "-");
                ReplaceConfFileLine("HandRelativeMovement = ", "HandRelativeMovement = -", "-");
            }
            else
            {
                ReplaceConfFileLine("HandRelativeMovement = ", "HandRelativeMovement = ", "-");
                ReplaceConfFileLine("HandRelativeMovement = 3", "HandRelativeMovement = 0", "-");
            }

        }

        private void tbNonStationaryScale_Scroll(object sender, EventArgs e)
        {
            lblNonStationaryScale.Text = tbNonStationaryScale.Value.ToString();
        }

        private void chkNonStationaryBoundary_CheckedChanged(object sender, EventArgs e)
        {
            if (chkNonStationaryBoundary.Checked)
            {
                chkNonStationaryBoundary.Text = "TRUE";
                chkAltRoomscaleMode.Checked = false;
            }
            else
            {
                chkNonStationaryBoundary.Text = "FALSE";
                chkDisableThumbMove.Checked = false;
            }
        }

        private void tbSwingSens_Scroll(object sender, EventArgs e)
        {
            lblSwingSens.Text = tbSwingSens.Value.ToString();
        }

        private void chkBtnMelee_CheckedChanged(object sender, EventArgs e)
        {
            if (chkBtnMelee.Checked)
            {
                chkBtnMelee.Text = "TRUE";
            }
            else
            {
                chkBtnMelee.Text = "FALSE";
            }
        }

        private void chkEnableHaptics_CheckedChanged(object sender, EventArgs e)
        {
            if (chkEnableHaptics.Checked)
            {
                chkEnableHaptics.Text = "TRUE";
            }
            else
            {
                chkEnableHaptics.Text = "FALSE";
            }
        }

        private void chkDisableThumbTurn_CheckedChanged(object sender, EventArgs e)
        {
            if (chkDisableThumbTurn.Checked)
            {
                chkDisableThumbTurn.Text = "TRUE";
            }
            else
            {
                chkDisableThumbTurn.Text = "FALSE";
            }
        }

        private void chkDisableThumbMove_CheckedChanged(object sender, EventArgs e)
        {
            if (chkDisableThumbMove.Checked)
            {
                chkDisableThumbMove.Text = "TRUE";
                chkNonStationaryBoundary.Checked = true;
            }
            else
            {
                chkDisableThumbMove.Text = "FALSE";
            }
        }

        private void WriteFOVValues(string valA, string valB, string valC, string valD)
        {
            try
            {
                string fovPath = Path.Combine(Application.StartupPath, fovFile);
                if (File.Exists(fovPath + ".bak"))
                {
                    File.Delete(fovPath + ".bak");
                }

                if (File.Exists(fovPath))
                {
                    File.Move(fovPath, fovPath + ".bak");
                }

                string[] fovLines = new string[6];

                fovLines[0] = valA;
                fovLines[1] = valB;
                fovLines[2] = valC;
                fovLines[3] = valD;
                fovLines[4] = wxrFOVW;
                fovLines[5] = wxrFOVH;

                File.WriteAllLines(fovPath, fovLines);

                lblSavedFOV.Visible = true;
                timSaveTimer.Enabled = true;
                timSaveTimer.Start();
            }
            catch
            {

            }
        }

        private void lstFOVPresets_SelectedIndexChanged(object sender, EventArgs e)
        {
            int index = lstFOVPresets.SelectedIndex;

            lblPresetName.Text = "";
            lblPresetValues.Text = "";

            if (index > -1)
            {
                if (fovPresets.Count > index)
                {
                    lblPresetName.Text = fovNames[index];
                    lblPresetValues.Text = "A: " + fovVarAs[index] + " B: " + fovVarBs[index] + " C: " + fovVarCs[index] + " D: " + fovVarDs[index];
                }
            }
        }

        private void btnApplyPreset_Click(object sender, EventArgs e)
        {
            int index = lstFOVPresets.SelectedIndex;

            if (index > -1)
            {
                if (fovPresets.Count > index)
                {
                    WriteFOVValues(fovVarAs[index], fovVarBs[index], fovVarCs[index], fovVarDs[index]);
                }
            }
        }

        private void btnSaveCustomFOV_Click(object sender, EventArgs e)
        {
            WriteFOVValues(varA.Value.ToString(), varB.Value.ToString(), varC.Value.ToString(), varD.Value.ToString());
        }

        private void varA_ValueChanged(object sender, EventArgs e)
        {

        }

        private void varC_ValueChanged(object sender, EventArgs e)
        {

        }

        private void varB_ValueChanged(object sender, EventArgs e)
        {

        }

        private void varD_ValueChanged(object sender, EventArgs e)
        {

        }

        private void chkAER_CheckedChanged(object sender, EventArgs e)
        {
            if (chkAER.Checked)
            {
                chkAER.Text = "TRUE";
                chkSeatedNonVR.Checked = false;
                chkSBS3D.Checked = false;
            }
            else
            {
                chkAER.Text = "FALSE";
            }
        }

        private void chkSnapTurn_CheckedChanged(object sender, EventArgs e)
        {
            if (chkSnapTurn.Checked)
            {
                chkSnapTurn.Text = "TRUE";
                lblSmoothTurn.Visible = false;
            }
            else
            {
                chkSnapTurn.Text = "FALSE";
                lblSmoothTurn.Visible = true;
            }
        }

        private void chkCombineReloadUse_CheckedChanged(object sender, EventArgs e)
        {
            if (chkCombineReloadUse.Checked)
            {
                chkCombineReloadUse.Text = "TRUE";
            }
            else
            {
                chkCombineReloadUse.Text = "FALSE";
            }
        }

        private void chkLeftHanded_CheckedChanged(object sender, EventArgs e)
        {
            if (chkLeftHanded.Checked)
            {
                chkLeftHanded.Text = "TRUE";
            }
            else
            {
                chkLeftHanded.Text = "FALSE";
            }
        }

        private void chkHandsFix_CheckedChanged(object sender, EventArgs e)
        {
            if (chkHandsFix.Checked)
            {
                chkHandsFix.Text = "TRUE";

                string handfixPath = Path.Combine(Application.StartupPath, handsFixFile);
                if (!File.Exists(handfixPath))
                {
                    File.WriteAllText(handfixPath, "This will invert the hands, use this if your hands are upside down in-game (eg: unrecognized headset). Delete this file to turn it off");
                }
            }
            else
            {
                chkHandsFix.Text = "FALSE";

                string handfixPath = Path.Combine(Application.StartupPath, handsFixFile);
                if (File.Exists(handfixPath))
                {
                    File.Delete(handfixPath);
                }
            }
        }

        private void chkSeatedNonVR_CheckedChanged(object sender, EventArgs e)
        {
            if (chkSeatedNonVR.Checked)
            {
                chkSeatedNonVR.Text = "TRUE";
                chkAER.Checked = false;
                chkSBS3D.Checked = false;
                lblNonVRWarn.Visible = true;

                string nonVRPath = Path.Combine(Application.StartupPath, nonVRFile);
                if (!File.Exists(nonVRPath))
                {
                    File.WriteAllText(nonVRPath, "2.0");
                }
            }
            else
            {
                chkSeatedNonVR.Text = "FALSE";
                lblNonVRWarn.Visible = false;

                string nonVRPath = Path.Combine(Application.StartupPath, nonVRFile);
                if (File.Exists(nonVRPath))
                {
                    File.Delete(nonVRPath);
                }
            }
        }

        private void label1_Click(object sender, EventArgs e)
        {

        }

        private void chkAltRoomscaleMode_CheckedChanged(object sender, EventArgs e)
        {
            if (chkAltRoomscaleMode.Checked)
            {
                chkNonStationaryBoundary.Checked = false;
                chkAltRoomscaleMode.Text = "TRUE";

                string altRoomscalePath = Path.Combine(Application.StartupPath, altRoomscaleFile);
                if (!File.Exists(altRoomscalePath))
                {
                    File.WriteAllText(altRoomscalePath, "Alternative Roomscale Mode Enabled! Delete this file to turn it off");
                }
            }
            else
            {
                chkAltRoomscaleMode.Text = "FALSE";

                string altRoomscalePath = Path.Combine(Application.StartupPath, altRoomscaleFile);
                if (File.Exists(altRoomscalePath))
                {
                    File.Delete(altRoomscalePath);
                }
            }
        }

        private void chkSwapThumbs_CheckedChanged(object sender, EventArgs e)
        {
            if (chkSwapThumbs.Checked)
            {
                chkSwapThumbs.Text = "TRUE";

                string thumbSwapPath = Path.Combine(Application.StartupPath, swapThumbsFile);
                if (!File.Exists(thumbSwapPath))
                {
                    File.WriteAllText(thumbSwapPath, "This will swap the thumbsticks eg: Left and Right. Delete this file to turn it off");
                }
            }
            else
            {
                chkSwapThumbs.Text = "FALSE";

                string thumbSwapPath = Path.Combine(Application.StartupPath, swapThumbsFile);
                if (File.Exists(thumbSwapPath))
                {
                    File.Delete(thumbSwapPath);
                }
            }
        }

        private void chkSBS3D_CheckedChanged(object sender, EventArgs e)
        {
            if (chkSBS3D.Checked)
            {
                chkSBS3D.Text = "TRUE";
                chkSeatedNonVR.Checked = false;
                chkAER.Checked = false;
            }
            else
            {
                chkSBS3D.Text = "FALSE";
            }
        }
    }
}
