namespace HWXR_ConfEdit
{
    partial class Form1
    {
        /// <summary>
        /// Required designer variable.
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// Clean up any resources being used.
        /// </summary>
        /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        /// <summary>
        /// Required method for Designer support - do not modify
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            this.components = new System.ComponentModel.Container();
            this.label1 = new System.Windows.Forms.Label();
            this.lblSaved = new System.Windows.Forms.Label();
            this.timSaveTimer = new System.Windows.Forms.Timer(this.components);
            this.tbNonStationaryScale = new System.Windows.Forms.TrackBar();
            this.btnSave = new System.Windows.Forms.Button();
            this.lblNonStationaryScale = new System.Windows.Forms.Label();
            this.label2 = new System.Windows.Forms.Label();
            this.label3 = new System.Windows.Forms.Label();
            this.chkNonStationaryBoundary = new System.Windows.Forms.CheckBox();
            this.label4 = new System.Windows.Forms.Label();
            this.tbSwingSens = new System.Windows.Forms.TrackBar();
            this.lblSwingSens = new System.Windows.Forms.Label();
            this.chkBtnMelee = new System.Windows.Forms.CheckBox();
            this.label5 = new System.Windows.Forms.Label();
            this.chkEnableHaptics = new System.Windows.Forms.CheckBox();
            this.label6 = new System.Windows.Forms.Label();
            this.chkDisableThumbTurn = new System.Windows.Forms.CheckBox();
            this.label7 = new System.Windows.Forms.Label();
            this.chkDisableThumbMove = new System.Windows.Forms.CheckBox();
            this.label8 = new System.Windows.Forms.Label();
            this.label9 = new System.Windows.Forms.Label();
            this.label10 = new System.Windows.Forms.Label();
            this.lblSavedFOV = new System.Windows.Forms.Label();
            this.btnApplyPreset = new System.Windows.Forms.Button();
            this.lstFOVPresets = new System.Windows.Forms.ListBox();
            this.btnSaveCustomFOV = new System.Windows.Forms.Button();
            this.label11 = new System.Windows.Forms.Label();
            this.lblPresetValues = new System.Windows.Forms.Label();
            this.lblPresetName = new System.Windows.Forms.Label();
            this.label12 = new System.Windows.Forms.Label();
            this.label13 = new System.Windows.Forms.Label();
            this.varA = new System.Windows.Forms.NumericUpDown();
            this.varB = new System.Windows.Forms.NumericUpDown();
            this.varC = new System.Windows.Forms.NumericUpDown();
            this.label14 = new System.Windows.Forms.Label();
            this.varD = new System.Windows.Forms.NumericUpDown();
            this.label15 = new System.Windows.Forms.Label();
            this.chkAER = new System.Windows.Forms.CheckBox();
            this.label16 = new System.Windows.Forms.Label();
            this.chkSnapTurn = new System.Windows.Forms.CheckBox();
            this.label17 = new System.Windows.Forms.Label();
            this.lblSmoothTurn = new System.Windows.Forms.Label();
            this.chkCombineReloadUse = new System.Windows.Forms.CheckBox();
            this.label18 = new System.Windows.Forms.Label();
            this.chkHandsFix = new System.Windows.Forms.CheckBox();
            this.label19 = new System.Windows.Forms.Label();
            this.chkSeatedNonVR = new System.Windows.Forms.CheckBox();
            this.label20 = new System.Windows.Forms.Label();
            this.lblNonVRWarn = new System.Windows.Forms.Label();
            this.label21 = new System.Windows.Forms.Label();
            this.chkAltRoomscaleMode = new System.Windows.Forms.CheckBox();
            this.label22 = new System.Windows.Forms.Label();
            this.chkSwapThumbs = new System.Windows.Forms.CheckBox();
            this.label23 = new System.Windows.Forms.Label();
            this.chkLeftHanded = new System.Windows.Forms.CheckBox();
            this.label24 = new System.Windows.Forms.Label();
            this.chkSBS3D = new System.Windows.Forms.CheckBox();
            this.label25 = new System.Windows.Forms.Label();
            ((System.ComponentModel.ISupportInitialize)(this.tbNonStationaryScale)).BeginInit();
            ((System.ComponentModel.ISupportInitialize)(this.tbSwingSens)).BeginInit();
            ((System.ComponentModel.ISupportInitialize)(this.varA)).BeginInit();
            ((System.ComponentModel.ISupportInitialize)(this.varB)).BeginInit();
            ((System.ComponentModel.ISupportInitialize)(this.varC)).BeginInit();
            ((System.ComponentModel.ISupportInitialize)(this.varD)).BeginInit();
            this.SuspendLayout();
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Font = new System.Drawing.Font("Microsoft Sans Serif", 12F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label1.Location = new System.Drawing.Point(161, 9);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(463, 20);
            this.label1.TabIndex = 0;
            this.label1.Text = "Modify the default HWXR values for config.txt and fov.txt";
            this.label1.Click += new System.EventHandler(this.label1_Click);
            // 
            // lblSaved
            // 
            this.lblSaved.AutoSize = true;
            this.lblSaved.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.lblSaved.Location = new System.Drawing.Point(438, 404);
            this.lblSaved.Name = "lblSaved";
            this.lblSaved.Size = new System.Drawing.Size(57, 17);
            this.lblSaved.TabIndex = 1;
            this.lblSaved.Text = "Saved!";
            this.lblSaved.Visible = false;
            // 
            // timSaveTimer
            // 
            this.timSaveTimer.Interval = 3000;
            this.timSaveTimer.Tick += new System.EventHandler(this.timSaveTimer_Tick);
            // 
            // tbNonStationaryScale
            // 
            this.tbNonStationaryScale.Location = new System.Drawing.Point(87, 375);
            this.tbNonStationaryScale.Maximum = 6;
            this.tbNonStationaryScale.Minimum = 1;
            this.tbNonStationaryScale.Name = "tbNonStationaryScale";
            this.tbNonStationaryScale.Size = new System.Drawing.Size(258, 45);
            this.tbNonStationaryScale.TabIndex = 2;
            this.tbNonStationaryScale.Value = 3;
            this.tbNonStationaryScale.Scroll += new System.EventHandler(this.tbNonStationaryScale_Scroll);
            // 
            // btnSave
            // 
            this.btnSave.Location = new System.Drawing.Point(501, 394);
            this.btnSave.Name = "btnSave";
            this.btnSave.Size = new System.Drawing.Size(240, 36);
            this.btnSave.TabIndex = 3;
            this.btnSave.Text = "Save Conf Settings";
            this.btnSave.UseVisualStyleBackColor = true;
            this.btnSave.Click += new System.EventHandler(this.btnSave_Click);
            // 
            // lblNonStationaryScale
            // 
            this.lblNonStationaryScale.AutoSize = true;
            this.lblNonStationaryScale.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.lblNonStationaryScale.Location = new System.Drawing.Point(274, 345);
            this.lblNonStationaryScale.Name = "lblNonStationaryScale";
            this.lblNonStationaryScale.Size = new System.Drawing.Size(17, 17);
            this.lblNonStationaryScale.TabIndex = 4;
            this.lblNonStationaryScale.Text = "3";
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label2.Location = new System.Drawing.Point(48, 311);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(251, 17);
            this.label2.TabIndex = 5;
            this.label2.Text = "Enable Non-Stationary Boundary:";
            // 
            // label3
            // 
            this.label3.AutoSize = true;
            this.label3.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label3.Location = new System.Drawing.Point(48, 345);
            this.label3.Name = "label3";
            this.label3.Size = new System.Drawing.Size(220, 17);
            this.label3.TabIndex = 6;
            this.label3.Text = "Non-Stationary Motion Scale:";
            // 
            // chkNonStationaryBoundary
            // 
            this.chkNonStationaryBoundary.AutoSize = true;
            this.chkNonStationaryBoundary.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkNonStationaryBoundary.Location = new System.Drawing.Point(305, 312);
            this.chkNonStationaryBoundary.Name = "chkNonStationaryBoundary";
            this.chkNonStationaryBoundary.Size = new System.Drawing.Size(64, 17);
            this.chkNonStationaryBoundary.TabIndex = 7;
            this.chkNonStationaryBoundary.Text = "FALSE";
            this.chkNonStationaryBoundary.UseVisualStyleBackColor = true;
            this.chkNonStationaryBoundary.CheckedChanged += new System.EventHandler(this.chkNonStationaryBoundary_CheckedChanged);
            // 
            // label4
            // 
            this.label4.AutoSize = true;
            this.label4.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label4.Location = new System.Drawing.Point(48, 426);
            this.label4.Name = "label4";
            this.label4.Size = new System.Drawing.Size(182, 17);
            this.label4.TabIndex = 8;
            this.label4.Text = "Melee Swing Sensitivity:";
            // 
            // tbSwingSens
            // 
            this.tbSwingSens.Location = new System.Drawing.Point(87, 456);
            this.tbSwingSens.Maximum = 6;
            this.tbSwingSens.Minimum = 1;
            this.tbSwingSens.Name = "tbSwingSens";
            this.tbSwingSens.Size = new System.Drawing.Size(258, 45);
            this.tbSwingSens.TabIndex = 9;
            this.tbSwingSens.Value = 3;
            this.tbSwingSens.Scroll += new System.EventHandler(this.tbSwingSens_Scroll);
            // 
            // lblSwingSens
            // 
            this.lblSwingSens.AutoSize = true;
            this.lblSwingSens.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.lblSwingSens.Location = new System.Drawing.Point(236, 426);
            this.lblSwingSens.Name = "lblSwingSens";
            this.lblSwingSens.Size = new System.Drawing.Size(17, 17);
            this.lblSwingSens.TabIndex = 10;
            this.lblSwingSens.Text = "3";
            // 
            // chkBtnMelee
            // 
            this.chkBtnMelee.AutoSize = true;
            this.chkBtnMelee.Checked = true;
            this.chkBtnMelee.CheckState = System.Windows.Forms.CheckState.Checked;
            this.chkBtnMelee.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkBtnMelee.Location = new System.Drawing.Point(654, 238);
            this.chkBtnMelee.Name = "chkBtnMelee";
            this.chkBtnMelee.Size = new System.Drawing.Size(60, 17);
            this.chkBtnMelee.TabIndex = 12;
            this.chkBtnMelee.Text = "TRUE";
            this.chkBtnMelee.UseVisualStyleBackColor = true;
            this.chkBtnMelee.CheckedChanged += new System.EventHandler(this.chkBtnMelee_CheckedChanged);
            // 
            // label5
            // 
            this.label5.AutoSize = true;
            this.label5.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label5.Location = new System.Drawing.Point(485, 236);
            this.label5.Name = "label5";
            this.label5.Size = new System.Drawing.Size(163, 17);
            this.label5.TabIndex = 11;
            this.label5.Text = "Enable Button Melee:";
            // 
            // chkEnableHaptics
            // 
            this.chkEnableHaptics.AutoSize = true;
            this.chkEnableHaptics.Checked = true;
            this.chkEnableHaptics.CheckState = System.Windows.Forms.CheckState.Checked;
            this.chkEnableHaptics.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkEnableHaptics.Location = new System.Drawing.Point(654, 215);
            this.chkEnableHaptics.Name = "chkEnableHaptics";
            this.chkEnableHaptics.Size = new System.Drawing.Size(60, 17);
            this.chkEnableHaptics.TabIndex = 14;
            this.chkEnableHaptics.Text = "TRUE";
            this.chkEnableHaptics.UseVisualStyleBackColor = true;
            this.chkEnableHaptics.CheckedChanged += new System.EventHandler(this.chkEnableHaptics_CheckedChanged);
            // 
            // label6
            // 
            this.label6.AutoSize = true;
            this.label6.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label6.Location = new System.Drawing.Point(526, 213);
            this.label6.Name = "label6";
            this.label6.Size = new System.Drawing.Size(122, 17);
            this.label6.TabIndex = 13;
            this.label6.Text = "Enable Haptics:";
            // 
            // chkDisableThumbTurn
            // 
            this.chkDisableThumbTurn.AutoSize = true;
            this.chkDisableThumbTurn.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkDisableThumbTurn.Location = new System.Drawing.Point(305, 261);
            this.chkDisableThumbTurn.Name = "chkDisableThumbTurn";
            this.chkDisableThumbTurn.Size = new System.Drawing.Size(64, 17);
            this.chkDisableThumbTurn.TabIndex = 16;
            this.chkDisableThumbTurn.Text = "FALSE";
            this.chkDisableThumbTurn.UseVisualStyleBackColor = true;
            this.chkDisableThumbTurn.CheckedChanged += new System.EventHandler(this.chkDisableThumbTurn_CheckedChanged);
            // 
            // label7
            // 
            this.label7.AutoSize = true;
            this.label7.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label7.Location = new System.Drawing.Point(84, 260);
            this.label7.Name = "label7";
            this.label7.Size = new System.Drawing.Size(215, 17);
            this.label7.TabIndex = 15;
            this.label7.Text = "Disable Thumbstick Turning:";
            // 
            // chkDisableThumbMove
            // 
            this.chkDisableThumbMove.AutoSize = true;
            this.chkDisableThumbMove.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkDisableThumbMove.Location = new System.Drawing.Point(305, 284);
            this.chkDisableThumbMove.Name = "chkDisableThumbMove";
            this.chkDisableThumbMove.Size = new System.Drawing.Size(64, 17);
            this.chkDisableThumbMove.TabIndex = 18;
            this.chkDisableThumbMove.Text = "FALSE";
            this.chkDisableThumbMove.UseVisualStyleBackColor = true;
            this.chkDisableThumbMove.CheckedChanged += new System.EventHandler(this.chkDisableThumbMove_CheckedChanged);
            // 
            // label8
            // 
            this.label8.AutoSize = true;
            this.label8.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label8.Location = new System.Drawing.Point(67, 281);
            this.label8.Name = "label8";
            this.label8.Size = new System.Drawing.Size(232, 17);
            this.label8.TabIndex = 17;
            this.label8.Text = "Disable Thumbstick Movement:";
            // 
            // label9
            // 
            this.label9.AutoSize = true;
            this.label9.Font = new System.Drawing.Font("Microsoft Sans Serif", 14.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label9.Location = new System.Drawing.Point(20, 34);
            this.label9.Name = "label9";
            this.label9.Size = new System.Drawing.Size(139, 24);
            this.label9.TabIndex = 19;
            this.label9.Text = "FOV Settings:";
            // 
            // label10
            // 
            this.label10.AutoSize = true;
            this.label10.Font = new System.Drawing.Font("Microsoft Sans Serif", 14.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label10.Location = new System.Drawing.Point(20, 213);
            this.label10.Name = "label10";
            this.label10.Size = new System.Drawing.Size(139, 24);
            this.label10.TabIndex = 23;
            this.label10.Text = "Conf Settings:";
            // 
            // lblSavedFOV
            // 
            this.lblSavedFOV.AutoSize = true;
            this.lblSavedFOV.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.lblSavedFOV.Location = new System.Drawing.Point(438, 178);
            this.lblSavedFOV.Name = "lblSavedFOV";
            this.lblSavedFOV.Size = new System.Drawing.Size(57, 17);
            this.lblSavedFOV.TabIndex = 24;
            this.lblSavedFOV.Text = "Saved!";
            this.lblSavedFOV.Visible = false;
            // 
            // btnApplyPreset
            // 
            this.btnApplyPreset.Location = new System.Drawing.Point(501, 115);
            this.btnApplyPreset.Name = "btnApplyPreset";
            this.btnApplyPreset.Size = new System.Drawing.Size(240, 36);
            this.btnApplyPreset.TabIndex = 25;
            this.btnApplyPreset.Text = "Apply and Save Preset FOV";
            this.btnApplyPreset.UseVisualStyleBackColor = true;
            this.btnApplyPreset.Click += new System.EventHandler(this.btnApplyPreset_Click);
            // 
            // lstFOVPresets
            // 
            this.lstFOVPresets.FormattingEnabled = true;
            this.lstFOVPresets.Location = new System.Drawing.Point(29, 83);
            this.lstFOVPresets.Name = "lstFOVPresets";
            this.lstFOVPresets.ScrollAlwaysVisible = true;
            this.lstFOVPresets.Size = new System.Drawing.Size(340, 69);
            this.lstFOVPresets.TabIndex = 26;
            this.lstFOVPresets.SelectedIndexChanged += new System.EventHandler(this.lstFOVPresets_SelectedIndexChanged);
            // 
            // btnSaveCustomFOV
            // 
            this.btnSaveCustomFOV.Location = new System.Drawing.Point(501, 168);
            this.btnSaveCustomFOV.Name = "btnSaveCustomFOV";
            this.btnSaveCustomFOV.Size = new System.Drawing.Size(240, 36);
            this.btnSaveCustomFOV.TabIndex = 27;
            this.btnSaveCustomFOV.Text = "Apply and Save Custom FOV";
            this.btnSaveCustomFOV.UseVisualStyleBackColor = true;
            this.btnSaveCustomFOV.Click += new System.EventHandler(this.btnSaveCustomFOV_Click);
            // 
            // label11
            // 
            this.label11.AutoSize = true;
            this.label11.Font = new System.Drawing.Font("Microsoft Sans Serif", 8F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label11.Location = new System.Drawing.Point(55, 161);
            this.label11.Name = "label11";
            this.label11.Size = new System.Drawing.Size(143, 39);
            this.label11.TabIndex = 28;
            this.label11.Text = "FOV_Width = A * FOVW + B\r\n\r\nFOV_Height = C * FOVH + D";
            // 
            // lblPresetValues
            // 
            this.lblPresetValues.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.lblPresetValues.Location = new System.Drawing.Point(375, 76);
            this.lblPresetValues.Name = "lblPresetValues";
            this.lblPresetValues.Size = new System.Drawing.Size(363, 34);
            this.lblPresetValues.TabIndex = 29;
            this.lblPresetValues.Text = "A: 1.0 B: 0.0 C: 1.0 D: 0.0";
            this.lblPresetValues.TextAlign = System.Drawing.ContentAlignment.TopRight;
            // 
            // lblPresetName
            // 
            this.lblPresetName.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.lblPresetName.Location = new System.Drawing.Point(165, 31);
            this.lblPresetName.Name = "lblPresetName";
            this.lblPresetName.Size = new System.Drawing.Size(576, 26);
            this.lblPresetName.TabIndex = 30;
            this.lblPresetName.Text = "PRESET NAME";
            this.lblPresetName.TextAlign = System.Drawing.ContentAlignment.BottomRight;
            // 
            // label12
            // 
            this.label12.AutoSize = true;
            this.label12.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label12.Location = new System.Drawing.Point(207, 158);
            this.label12.Name = "label12";
            this.label12.Size = new System.Drawing.Size(23, 17);
            this.label12.TabIndex = 31;
            this.label12.Text = "A:";
            // 
            // label13
            // 
            this.label13.AutoSize = true;
            this.label13.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label13.Location = new System.Drawing.Point(291, 158);
            this.label13.Name = "label13";
            this.label13.Size = new System.Drawing.Size(23, 17);
            this.label13.TabIndex = 32;
            this.label13.Text = "B:";
            // 
            // varA
            // 
            this.varA.DecimalPlaces = 2;
            this.varA.Location = new System.Drawing.Point(236, 158);
            this.varA.Maximum = new decimal(new int[] {
            3,
            0,
            0,
            0});
            this.varA.Minimum = new decimal(new int[] {
            1,
            0,
            0,
            65536});
            this.varA.Name = "varA";
            this.varA.Size = new System.Drawing.Size(49, 20);
            this.varA.TabIndex = 33;
            this.varA.Value = new decimal(new int[] {
            1,
            0,
            0,
            0});
            this.varA.ValueChanged += new System.EventHandler(this.varA_ValueChanged);
            // 
            // varB
            // 
            this.varB.Location = new System.Drawing.Point(320, 158);
            this.varB.Maximum = new decimal(new int[] {
            150,
            0,
            0,
            0});
            this.varB.Minimum = new decimal(new int[] {
            150,
            0,
            0,
            -2147483648});
            this.varB.Name = "varB";
            this.varB.Size = new System.Drawing.Size(49, 20);
            this.varB.TabIndex = 34;
            this.varB.ValueChanged += new System.EventHandler(this.varB_ValueChanged);
            // 
            // varC
            // 
            this.varC.DecimalPlaces = 2;
            this.varC.Location = new System.Drawing.Point(236, 184);
            this.varC.Maximum = new decimal(new int[] {
            3,
            0,
            0,
            0});
            this.varC.Minimum = new decimal(new int[] {
            1,
            0,
            0,
            65536});
            this.varC.Name = "varC";
            this.varC.Size = new System.Drawing.Size(49, 20);
            this.varC.TabIndex = 36;
            this.varC.Value = new decimal(new int[] {
            1,
            0,
            0,
            0});
            this.varC.ValueChanged += new System.EventHandler(this.varC_ValueChanged);
            // 
            // label14
            // 
            this.label14.AutoSize = true;
            this.label14.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label14.Location = new System.Drawing.Point(207, 184);
            this.label14.Name = "label14";
            this.label14.Size = new System.Drawing.Size(23, 17);
            this.label14.TabIndex = 35;
            this.label14.Text = "C:";
            // 
            // varD
            // 
            this.varD.Location = new System.Drawing.Point(320, 184);
            this.varD.Maximum = new decimal(new int[] {
            150,
            0,
            0,
            0});
            this.varD.Minimum = new decimal(new int[] {
            150,
            0,
            0,
            -2147483648});
            this.varD.Name = "varD";
            this.varD.Size = new System.Drawing.Size(49, 20);
            this.varD.TabIndex = 38;
            this.varD.ValueChanged += new System.EventHandler(this.varD_ValueChanged);
            // 
            // label15
            // 
            this.label15.AutoSize = true;
            this.label15.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label15.Location = new System.Drawing.Point(291, 184);
            this.label15.Name = "label15";
            this.label15.Size = new System.Drawing.Size(24, 17);
            this.label15.TabIndex = 37;
            this.label15.Text = "D:";
            // 
            // chkAER
            // 
            this.chkAER.AutoSize = true;
            this.chkAER.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkAER.Location = new System.Drawing.Point(654, 285);
            this.chkAER.Name = "chkAER";
            this.chkAER.Size = new System.Drawing.Size(64, 17);
            this.chkAER.TabIndex = 40;
            this.chkAER.Text = "FALSE";
            this.chkAER.UseVisualStyleBackColor = true;
            this.chkAER.CheckedChanged += new System.EventHandler(this.chkAER_CheckedChanged);
            // 
            // label16
            // 
            this.label16.AutoSize = true;
            this.label16.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label16.Location = new System.Drawing.Point(432, 285);
            this.label16.Name = "label16";
            this.label16.Size = new System.Drawing.Size(216, 17);
            this.label16.TabIndex = 39;
            this.label16.Text = "Alternate Eye Rendering 3D:";
            // 
            // chkSnapTurn
            // 
            this.chkSnapTurn.AutoSize = true;
            this.chkSnapTurn.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkSnapTurn.Location = new System.Drawing.Point(654, 331);
            this.chkSnapTurn.Name = "chkSnapTurn";
            this.chkSnapTurn.Size = new System.Drawing.Size(64, 17);
            this.chkSnapTurn.TabIndex = 42;
            this.chkSnapTurn.Text = "FALSE";
            this.chkSnapTurn.UseVisualStyleBackColor = true;
            this.chkSnapTurn.CheckedChanged += new System.EventHandler(this.chkSnapTurn_CheckedChanged);
            // 
            // label17
            // 
            this.label17.AutoSize = true;
            this.label17.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label17.Location = new System.Drawing.Point(482, 330);
            this.label17.Name = "label17";
            this.label17.Size = new System.Drawing.Size(166, 17);
            this.label17.TabIndex = 41;
            this.label17.Text = "Enable Snap Turning:";
            // 
            // lblSmoothTurn
            // 
            this.lblSmoothTurn.AutoSize = true;
            this.lblSmoothTurn.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.lblSmoothTurn.Location = new System.Drawing.Point(654, 351);
            this.lblSmoothTurn.Name = "lblSmoothTurn";
            this.lblSmoothTurn.Size = new System.Drawing.Size(87, 13);
            this.lblSmoothTurn.TabIndex = 43;
            this.lblSmoothTurn.Text = "(Smooth Turn)";
            // 
            // chkCombineReloadUse
            // 
            this.chkCombineReloadUse.AutoSize = true;
            this.chkCombineReloadUse.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkCombineReloadUse.Location = new System.Drawing.Point(654, 371);
            this.chkCombineReloadUse.Name = "chkCombineReloadUse";
            this.chkCombineReloadUse.Size = new System.Drawing.Size(64, 17);
            this.chkCombineReloadUse.TabIndex = 45;
            this.chkCombineReloadUse.Text = "FALSE";
            this.chkCombineReloadUse.UseVisualStyleBackColor = true;
            this.chkCombineReloadUse.CheckedChanged += new System.EventHandler(this.chkCombineReloadUse_CheckedChanged);
            // 
            // label18
            // 
            this.label18.AutoSize = true;
            this.label18.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label18.Location = new System.Drawing.Point(424, 370);
            this.label18.Name = "label18";
            this.label18.Size = new System.Drawing.Size(224, 17);
            this.label18.TabIndex = 44;
            this.label18.Text = "Combine Use/Reload Buttons:";
            // 
            // chkHandsFix
            // 
            this.chkHandsFix.AutoSize = true;
            this.chkHandsFix.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkHandsFix.ForeColor = System.Drawing.SystemColors.GrayText;
            this.chkHandsFix.Location = new System.Drawing.Point(677, 486);
            this.chkHandsFix.Name = "chkHandsFix";
            this.chkHandsFix.Size = new System.Drawing.Size(64, 17);
            this.chkHandsFix.TabIndex = 47;
            this.chkHandsFix.Text = "FALSE";
            this.chkHandsFix.UseVisualStyleBackColor = true;
            this.chkHandsFix.CheckedChanged += new System.EventHandler(this.chkHandsFix_CheckedChanged);
            // 
            // label19
            // 
            this.label19.AutoSize = true;
            this.label19.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label19.ForeColor = System.Drawing.SystemColors.GrayText;
            this.label19.Location = new System.Drawing.Point(523, 485);
            this.label19.Name = "label19";
            this.label19.Size = new System.Drawing.Size(148, 17);
            this.label19.TabIndex = 46;
            this.label19.Text = "Inverted Hands Fix:";
            // 
            // chkSeatedNonVR
            // 
            this.chkSeatedNonVR.AutoSize = true;
            this.chkSeatedNonVR.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkSeatedNonVR.ForeColor = System.Drawing.SystemColors.GrayText;
            this.chkSeatedNonVR.Location = new System.Drawing.Point(677, 532);
            this.chkSeatedNonVR.Name = "chkSeatedNonVR";
            this.chkSeatedNonVR.Size = new System.Drawing.Size(64, 17);
            this.chkSeatedNonVR.TabIndex = 49;
            this.chkSeatedNonVR.Text = "FALSE";
            this.chkSeatedNonVR.UseVisualStyleBackColor = true;
            this.chkSeatedNonVR.CheckedChanged += new System.EventHandler(this.chkSeatedNonVR_CheckedChanged);
            // 
            // label20
            // 
            this.label20.AutoSize = true;
            this.label20.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label20.ForeColor = System.Drawing.SystemColors.GrayText;
            this.label20.Location = new System.Drawing.Point(502, 531);
            this.label20.Name = "label20";
            this.label20.Size = new System.Drawing.Size(169, 17);
            this.label20.TabIndex = 48;
            this.label20.Text = "Seated Non-VR Mode:";
            // 
            // lblNonVRWarn
            // 
            this.lblNonVRWarn.AutoSize = true;
            this.lblNonVRWarn.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.lblNonVRWarn.ForeColor = System.Drawing.SystemColors.GrayText;
            this.lblNonVRWarn.Location = new System.Drawing.Point(21, 523);
            this.lblNonVRWarn.Name = "lblNonVRWarn";
            this.lblNonVRWarn.Size = new System.Drawing.Size(395, 26);
            this.lblNonVRWarn.TabIndex = 50;
            this.lblNonVRWarn.Text = "NOTE: Non-VR Mode Scales Head Rotation In Windowed Mode,\r\nEdit nonvr.txt to adjus" +
    "t scale (default 2x), AER and SBS 3D disabled";
            this.lblNonVRWarn.Visible = false;
            // 
            // label21
            // 
            this.label21.AutoSize = true;
            this.label21.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label21.ForeColor = System.Drawing.SystemColors.GrayText;
            this.label21.Location = new System.Drawing.Point(535, 444);
            this.label21.Name = "label21";
            this.label21.Size = new System.Drawing.Size(206, 13);
            this.label21.TabIndex = 51;
            this.label21.Text = "ADVANCED SECTION (auto-saves)";
            // 
            // chkAltRoomscaleMode
            // 
            this.chkAltRoomscaleMode.AutoSize = true;
            this.chkAltRoomscaleMode.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkAltRoomscaleMode.ForeColor = System.Drawing.SystemColors.GrayText;
            this.chkAltRoomscaleMode.Location = new System.Drawing.Point(677, 463);
            this.chkAltRoomscaleMode.Name = "chkAltRoomscaleMode";
            this.chkAltRoomscaleMode.Size = new System.Drawing.Size(64, 17);
            this.chkAltRoomscaleMode.TabIndex = 53;
            this.chkAltRoomscaleMode.Text = "FALSE";
            this.chkAltRoomscaleMode.UseVisualStyleBackColor = true;
            this.chkAltRoomscaleMode.CheckedChanged += new System.EventHandler(this.chkAltRoomscaleMode_CheckedChanged);
            // 
            // label22
            // 
            this.label22.AutoSize = true;
            this.label22.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label22.ForeColor = System.Drawing.SystemColors.GrayText;
            this.label22.Location = new System.Drawing.Point(464, 462);
            this.label22.Name = "label22";
            this.label22.Size = new System.Drawing.Size(207, 17);
            this.label22.TabIndex = 52;
            this.label22.Text = "Alternate Roomscale Mode:";
            // 
            // chkSwapThumbs
            // 
            this.chkSwapThumbs.AutoSize = true;
            this.chkSwapThumbs.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkSwapThumbs.ForeColor = System.Drawing.SystemColors.GrayText;
            this.chkSwapThumbs.Location = new System.Drawing.Point(677, 509);
            this.chkSwapThumbs.Name = "chkSwapThumbs";
            this.chkSwapThumbs.Size = new System.Drawing.Size(64, 17);
            this.chkSwapThumbs.TabIndex = 55;
            this.chkSwapThumbs.Text = "FALSE";
            this.chkSwapThumbs.UseVisualStyleBackColor = true;
            this.chkSwapThumbs.CheckedChanged += new System.EventHandler(this.chkSwapThumbs_CheckedChanged);
            // 
            // label23
            // 
            this.label23.AutoSize = true;
            this.label23.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label23.ForeColor = System.Drawing.SystemColors.GrayText;
            this.label23.Location = new System.Drawing.Point(525, 508);
            this.label23.Name = "label23";
            this.label23.Size = new System.Drawing.Size(146, 17);
            this.label23.TabIndex = 54;
            this.label23.Text = "Swap Thumbsticks:";
            // 
            // chkLeftHanded
            // 
            this.chkLeftHanded.AutoSize = true;
            this.chkLeftHanded.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkLeftHanded.Location = new System.Drawing.Point(654, 262);
            this.chkLeftHanded.Name = "chkLeftHanded";
            this.chkLeftHanded.Size = new System.Drawing.Size(64, 17);
            this.chkLeftHanded.TabIndex = 57;
            this.chkLeftHanded.Text = "FALSE";
            this.chkLeftHanded.UseVisualStyleBackColor = true;
            this.chkLeftHanded.CheckedChanged += new System.EventHandler(this.chkLeftHanded_CheckedChanged);
            // 
            // label24
            // 
            this.label24.AutoSize = true;
            this.label24.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label24.Location = new System.Drawing.Point(502, 261);
            this.label24.Name = "label24";
            this.label24.Size = new System.Drawing.Size(146, 17);
            this.label24.TabIndex = 56;
            this.label24.Text = "Left Handed Mode:";
            // 
            // chkSBS3D
            // 
            this.chkSBS3D.AutoSize = true;
            this.chkSBS3D.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.chkSBS3D.Location = new System.Drawing.Point(654, 308);
            this.chkSBS3D.Name = "chkSBS3D";
            this.chkSBS3D.Size = new System.Drawing.Size(64, 17);
            this.chkSBS3D.TabIndex = 59;
            this.chkSBS3D.Text = "FALSE";
            this.chkSBS3D.UseVisualStyleBackColor = true;
            this.chkSBS3D.CheckedChanged += new System.EventHandler(this.chkSBS3D_CheckedChanged);
            // 
            // label25
            // 
            this.label25.AutoSize = true;
            this.label25.Font = new System.Drawing.Font("Microsoft Sans Serif", 10F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.label25.Location = new System.Drawing.Point(527, 307);
            this.label25.Name = "label25";
            this.label25.Size = new System.Drawing.Size(121, 17);
            this.label25.TabIndex = 58;
            this.label25.Text = "SBS Stereo 3D:";
            // 
            // Form1
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(784, 561);
            this.Controls.Add(this.chkSBS3D);
            this.Controls.Add(this.label25);
            this.Controls.Add(this.chkLeftHanded);
            this.Controls.Add(this.label24);
            this.Controls.Add(this.chkSwapThumbs);
            this.Controls.Add(this.label23);
            this.Controls.Add(this.chkAltRoomscaleMode);
            this.Controls.Add(this.label22);
            this.Controls.Add(this.label21);
            this.Controls.Add(this.lblNonVRWarn);
            this.Controls.Add(this.chkSeatedNonVR);
            this.Controls.Add(this.label20);
            this.Controls.Add(this.chkHandsFix);
            this.Controls.Add(this.label19);
            this.Controls.Add(this.chkCombineReloadUse);
            this.Controls.Add(this.label18);
            this.Controls.Add(this.lblSmoothTurn);
            this.Controls.Add(this.chkSnapTurn);
            this.Controls.Add(this.label17);
            this.Controls.Add(this.chkAER);
            this.Controls.Add(this.label16);
            this.Controls.Add(this.varD);
            this.Controls.Add(this.label15);
            this.Controls.Add(this.varC);
            this.Controls.Add(this.label14);
            this.Controls.Add(this.varB);
            this.Controls.Add(this.varA);
            this.Controls.Add(this.label13);
            this.Controls.Add(this.label12);
            this.Controls.Add(this.lblPresetName);
            this.Controls.Add(this.lblPresetValues);
            this.Controls.Add(this.label11);
            this.Controls.Add(this.btnSaveCustomFOV);
            this.Controls.Add(this.lstFOVPresets);
            this.Controls.Add(this.btnApplyPreset);
            this.Controls.Add(this.lblSavedFOV);
            this.Controls.Add(this.label10);
            this.Controls.Add(this.label9);
            this.Controls.Add(this.chkDisableThumbMove);
            this.Controls.Add(this.label8);
            this.Controls.Add(this.chkDisableThumbTurn);
            this.Controls.Add(this.label7);
            this.Controls.Add(this.chkEnableHaptics);
            this.Controls.Add(this.label6);
            this.Controls.Add(this.chkBtnMelee);
            this.Controls.Add(this.label5);
            this.Controls.Add(this.lblSwingSens);
            this.Controls.Add(this.tbSwingSens);
            this.Controls.Add(this.label4);
            this.Controls.Add(this.chkNonStationaryBoundary);
            this.Controls.Add(this.label3);
            this.Controls.Add(this.label2);
            this.Controls.Add(this.lblNonStationaryScale);
            this.Controls.Add(this.btnSave);
            this.Controls.Add(this.tbNonStationaryScale);
            this.Controls.Add(this.lblSaved);
            this.Controls.Add(this.label1);
            this.MaximizeBox = false;
            this.MinimizeBox = false;
            this.Name = "Form1";
            this.Text = "HWXR Conf Editor";
            this.Load += new System.EventHandler(this.Form1_Load);
            ((System.ComponentModel.ISupportInitialize)(this.tbNonStationaryScale)).EndInit();
            ((System.ComponentModel.ISupportInitialize)(this.tbSwingSens)).EndInit();
            ((System.ComponentModel.ISupportInitialize)(this.varA)).EndInit();
            ((System.ComponentModel.ISupportInitialize)(this.varB)).EndInit();
            ((System.ComponentModel.ISupportInitialize)(this.varC)).EndInit();
            ((System.ComponentModel.ISupportInitialize)(this.varD)).EndInit();
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.Label lblSaved;
        private System.Windows.Forms.Timer timSaveTimer;
        private System.Windows.Forms.TrackBar tbNonStationaryScale;
        private System.Windows.Forms.Button btnSave;
        private System.Windows.Forms.Label lblNonStationaryScale;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.CheckBox chkNonStationaryBoundary;
        private System.Windows.Forms.Label label4;
        private System.Windows.Forms.TrackBar tbSwingSens;
        private System.Windows.Forms.Label lblSwingSens;
        private System.Windows.Forms.CheckBox chkBtnMelee;
        private System.Windows.Forms.Label label5;
        private System.Windows.Forms.CheckBox chkEnableHaptics;
        private System.Windows.Forms.Label label6;
        private System.Windows.Forms.CheckBox chkDisableThumbTurn;
        private System.Windows.Forms.Label label7;
        private System.Windows.Forms.CheckBox chkDisableThumbMove;
        private System.Windows.Forms.Label label8;
        private System.Windows.Forms.Label label9;
        private System.Windows.Forms.Label label10;
        private System.Windows.Forms.Label lblSavedFOV;
        private System.Windows.Forms.Button btnApplyPreset;
        private System.Windows.Forms.ListBox lstFOVPresets;
        private System.Windows.Forms.Button btnSaveCustomFOV;
        private System.Windows.Forms.Label label11;
        private System.Windows.Forms.Label lblPresetValues;
        private System.Windows.Forms.Label lblPresetName;
        private System.Windows.Forms.Label label12;
        private System.Windows.Forms.Label label13;
        private System.Windows.Forms.NumericUpDown varA;
        private System.Windows.Forms.NumericUpDown varB;
        private System.Windows.Forms.NumericUpDown varC;
        private System.Windows.Forms.Label label14;
        private System.Windows.Forms.NumericUpDown varD;
        private System.Windows.Forms.Label label15;
        private System.Windows.Forms.CheckBox chkAER;
        private System.Windows.Forms.Label label16;
        private System.Windows.Forms.CheckBox chkSnapTurn;
        private System.Windows.Forms.Label label17;
        private System.Windows.Forms.Label lblSmoothTurn;
        private System.Windows.Forms.CheckBox chkCombineReloadUse;
        private System.Windows.Forms.Label label18;
        private System.Windows.Forms.CheckBox chkHandsFix;
        private System.Windows.Forms.Label label19;
        private System.Windows.Forms.CheckBox chkSeatedNonVR;
        private System.Windows.Forms.Label label20;
        private System.Windows.Forms.Label lblNonVRWarn;
        private System.Windows.Forms.Label label21;
        private System.Windows.Forms.CheckBox chkAltRoomscaleMode;
        private System.Windows.Forms.Label label22;
        private System.Windows.Forms.CheckBox chkSwapThumbs;
        private System.Windows.Forms.Label label23;
        private System.Windows.Forms.CheckBox chkLeftHanded;
        private System.Windows.Forms.Label label24;
        private System.Windows.Forms.CheckBox chkSBS3D;
        private System.Windows.Forms.Label label25;
    }
}

